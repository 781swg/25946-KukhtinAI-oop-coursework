#!/usr/bin/env python3
"""Run tests/scenarios; combine actual LLVM coverage and Doxygen XML into a report.

Uses only the Python standard library. Generated files belong to the build tree.
"""
import argparse
import datetime
import html
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def run(command, *, env=None, input_text=None, cwd=None, separate_stderr=False):
    return subprocess.run([str(x) for x in command], input=input_text, text=True,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE if separate_stderr else subprocess.STDOUT,
                          env=env, cwd=cwd or ROOT, timeout=180)


def llvm_tool(name):
    found = shutil.which(name)
    if found:
        return found
    xcrun = shutil.which('xcrun')
    if xcrun:
        result = run([xcrun, '--find', name])
        if result.returncode == 0:
            return result.stdout.strip()
    raise RuntimeError(f'{name} not found; install LLVM and add its bin directory to PATH')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build-dir', required=True, type=Path)
    parser.add_argument('--min-line-coverage', type=float, default=90)
    args = parser.parse_args()
    build = args.build_dir.resolve()
    report = build / 'report'
    report.mkdir(exist_ok=True)
    raw = report / 'profiles'
    # Remove only this generator's old profiles: stale results cannot inflate coverage.
    if raw.exists():
        shutil.rmtree(raw)
    raw.mkdir()
    env = os.environ.copy()
    env['LLVM_PROFILE_FILE'] = str(raw / '%p-%m.profraw')
    env['ATM_ARTIFACT_DIR'] = str(report / 'screenshots')
    result = run(['ctest', '--test-dir', build, '--output-on-failure', '--output-junit', report / 'junit.xml'], env=env)
    (report / 'tests.log').write_text(result.stdout, encoding='utf-8')
    tests_ok = result.returncode == 0
    junit = ET.parse(report / 'junit.xml').getroot()
    cases = list(junit.iter('testcase'))
    failures = sum(case.find('failure') is not None or case.find('error') is not None for case in cases)
    skipped = sum(case.find('skipped') is not None for case in cases)
    exe = build / ('atm_simulator.exe' if os.name == 'nt' else 'atm_simulator')
    if not exe.exists():
        exe = build / 'Debug' / exe.name
    scenarios = []
    with tempfile.TemporaryDirectory(prefix='atm-console-') as temporary:
        directory = Path(temporary)
        state = directory / 'state.sqlite3'

        def scenario(code, title, commands, expected, *, path=state, returncode=0, binary=exe, extra=(), custom_env=None):
            execution = run([binary, path, *extra], input_text=commands, env=custom_env or env)
            missing = [part for part in expected if part not in execution.stdout]
            passed = execution.returncode == returncode and not missing
            (report / f'{code}.log').write_text(execution.stdout, encoding='utf-8')
            scenarios.append({'code': code, 'title': title, 'passed': passed,
                              'exit': execution.returncode, 'missing': missing})

        scenario('S01', 'Клиент: баланс, внесение, снятие, история, кассеты, чек',
                 '1\n0001\n1234\n1\n2\n1\n1\n0\ny\n3\n600\ny\n4\n5\n6\n1\ny\n0\n0\n',
                 ['Balance: 1000 RUB', 'Deposit completed', 'Issued: 100 RUB x 1, 500 RUB x 1',
                  'Balance: 1600 RUB', 'Receipt saved:', 'Card returned. Session ended.'])
        scenario('S02', 'Перезапуск сохраняет баланс и историю',
                 '1\n0001\n1234\n1\n4\n6\n2\nn\n0\n0\n',
                 ['Balance: 1000 RUB', '#1 | Deposit | 600 RUB | Success', '#2 | Withdraw | 600 RUB | Success', 'ATM RECEIPT #2'])
        scenario('S03', 'Администратор: клиенты, счета, карты, реестры, кассеты',
                 '2\nwrong\n2\n123\n1\nAlice\n2\n0002\n3\n0002\n5678\n4\n5\n1\n1\n1\ny\n5\n1\n0\n0\nn\n9\n0\n0\n',
                 ['Wrong administrator password', 'Client created: 0002', 'Account created: 0002',
                  'Card issued: 0002', 'Client 0002: Alice', 'Card 0002', 'Cassettes replenished', 'Replenishment cancelled', 'Unknown command'])
        scenario('S04', 'Новый счёт изолирован от учебного',
                 '1\n0002\n5678\n1\n4\n0\n0\n', ['Balance: 0 RUB', 'No operations yet'])
        scenario('S05', 'Отмена внесения и снятия; неверный формат; отказ и чек отказа',
                 '1\n0001\n1234\n2\n1\n0\n0\nn\n3\n500\nn\n2\nabc\n3\n150\ny\n3\n-1\ny\n3\n999999\ny\n6\n999\n6\n0\n9\n0\n0\n',
                 ['Cancelled. Notes returned', 'Operation cancelled', 'Enter a whole number',
                  'Amount must be a multiple of 100', 'Amount must be positive', 'Insufficient account balance',
                  'Operation not found', 'Invalid operation number', 'Unknown command'])
        scenario('S06', 'Ошибки административных форм не создают объектов',
                 '2\n123\n1\n   \n2\nmissing\n3\nmissing\n1111\n3\n0001\nabc\n5\n-1\n0\n0\ny\n0\n0\n',
                 ['Client number and name must not be empty', 'Unknown client', 'Unknown account',
                  'Invalid card', 'Note count must be non-negative'])
        scenario('S07', 'Неизвестная карта и возврат до PIN',
                 '9\n1\n9999\n1\n0001\nc\n0\n', ['Unknown command', 'Unknown card', 'Card returned. Session ended.'])
        scenario('S08', 'Блокировка карты после трёх ошибок PIN',
                 '1\n0001\n0000\n0000\n0000\n0\n', ['Attempts left: 2', 'Attempts left: 1', 'Card blocked.'])
        scenario('S09', 'Блокировка сохраняется, другая карта продолжает работать',
                 '1\n0001\n1\n0002\n5678\n1\n0\n0\n', ['Card blocked.', 'Balance: 0 RUB'])
        corrupt = directory / 'corrupt.sqlite3'
        corrupt.write_text('broken state', encoding='utf-8')
        scenario('S10', 'Повреждённый файл не заменяется учебными данными', '0\n',
                 ['Cannot open simulator:'], path=corrupt, returncode=1)
        scenarios[-1]['passed'] &= corrupt.read_text() == 'broken state'
        scenario('S11', 'Конец ввода безопасно завершает обслуживание', '1\n0002\n5678\n',
                 ['Card returned. Session ended.'])
        graphical = build / ('atm_mockup.exe' if os.name == 'nt' else 'atm_mockup')
        if graphical.exists():
            headless = env.copy()
            headless['SDL_VIDEODRIVER'] = 'dummy'
            scenario('S12', 'SDL: создание окна, один кадр и штатное закрытие', '', [],
                     path=directory / 'graphical.sqlite3', binary=graphical, extra=('--smoke-test',), custom_env=headless)
            scenario('S13', 'SDL: ошибка загрузки состояния корректно завершает запуск', '',
                     ['Cannot run ATM interface:'], path=corrupt, binary=graphical, returncode=1, custom_env=headless)
        # Cover default-path startup without writing beside the real executable.
        copied = directory / exe.name
        shutil.copy2(exe, copied)
        default_run = run([copied], input_text='0\n', env=env)
        scenarios.append({'code': 'S14', 'title': 'Запуск с путём состояния по умолчанию',
                          'passed': default_run.returncode == 0 and (directory / 'data' / 'atm_state.sqlite3').exists(),
                          'exit': default_run.returncode, 'missing': []})
        (report / 'S14.log').write_text(default_run.stdout, encoding='utf-8')

    (report / 'scenarios.json').write_text(json.dumps(scenarios, ensure_ascii=False, indent=2), encoding='utf-8')
    cov, prof = llvm_tool('llvm-cov'), llvm_tool('llvm-profdata')
    profiles = list(raw.glob('*.profraw'))
    if not profiles:
        raise RuntimeError('No profiles: configure with -DENABLE_COVERAGE=ON before generating the report')
    profile = report / 'coverage.profdata'
    merged = run([prof, 'merge', '-sparse', *profiles, '-o', profile])
    if merged.returncode:
        raise RuntimeError(merged.stdout)
    objects = [build / 'atm_tests', exe, build / 'atm_view_tests', build / 'atm_mockup']
    objects = [obj for obj in objects if obj.exists()]
    options = [str(objects[0])]
    for obj in objects[1:]:
        options += ['-object', str(obj)]
    options += [f'-instr-profile={profile}', r'-ignore-filename-regex=(/tests/|/_deps/|/usr/|/Library/|/opt/)']
    # Source files are explicitly listed to avoid counting vendored libraries and test code.
    source_paths = {path for module in ('app', 'my_lib')
                    for path in (ROOT / module).rglob('*') if path.suffix in ('.h', '.cpp')}
    sources = [str(path) for path in sorted(source_paths)]
    export = run([cov, 'export', *options, *sources], separate_stderr=True)
    (report / 'coverage-warnings.log').write_text(export.stderr, encoding='utf-8')
    if export.returncode:
        raise RuntimeError(export.stdout)
    coverage = json.loads(export.stdout)
    (report / 'coverage.json').write_text(export.stdout, encoding='utf-8')
    summary = run([cov, 'report', *options, *sources])
    (report / 'coverage.txt').write_text(summary.stdout, encoding='utf-8')
    shown = run([cov, 'show', *options, '-format=html', '-show-line-counts-or-regions',
                 '-show-branches=count', f'-output-dir={report / "coverage"}', *sources])
    if shown.returncode:
        raise RuntimeError(shown.stdout)
    data = coverage['data'][0]
    files = [file for file in data['files'] if Path(file['filename']).resolve() in source_paths]
    line_count = sum(file['summary']['lines']['count'] for file in files)
    line_covered = sum(file['summary']['lines']['covered'] for file in files)
    line_percent = line_covered * 100 / line_count if line_count else 0
    functions = sum(file['summary']['functions']['count'] for file in files)
    functions_covered = sum(file['summary']['functions']['covered'] for file in files)
    branches = sum(file['summary']['branches']['count'] for file in files)
    branches_covered = sum(file['summary']['branches']['covered'] for file in files)
    branch_percent = branches_covered * 100 / branches if branches else 0
    # The class list comes from this build's Doxygen output, not a handwritten inventory.
    docs = build / 'docs' / 'xml'
    class_rows = []
    index = ET.parse(docs / 'index.xml').getroot()
    for item in index.findall("compound[@kind='class']"):
        compound = ET.parse(docs / (item.attrib['refid'] + '.xml')).getroot().find('compounddef')
        name = compound.findtext('compoundname')
        brief = ' '.join(''.join(compound.find('briefdescription').itertext()).split())
        bases = ', '.join(base.text or '' for base in compound.findall('basecompoundref'))
        class_rows.append((name, brief, bases or '—'))
    timestamp = datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=7))).isoformat(timespec='seconds')
    scenario_failures = sum(not scenario['passed'] for scenario in scenarios)
    metrics = {'generated_at': timestamp, 'tests': len(cases), 'test_failures': failures,
               'skipped': skipped, 'scenarios': len(scenarios), 'scenario_failures': scenario_failures,
               'lines': line_count, 'lines_covered': line_covered, 'line_percent': line_percent,
               'functions': functions, 'functions_covered': functions_covered,
               'branches': branches, 'branches_covered': branches_covered, 'branch_percent': branch_percent, 'doxygen_classes': len(class_rows)}
    (report / 'summary.json').write_text(json.dumps(metrics, ensure_ascii=False, indent=2), encoding='utf-8')
    def escape(value): return html.escape(str(value))
    test_rows = ''.join(f'<tr><td>{escape(case.attrib.get("name"))}</td><td>{"FAIL" if case.find("failure") is not None or case.find("error") is not None else ("SKIPPED" if case.find("skipped") is not None else "PASS")}</td></tr>' for case in cases)
    scenario_rows = ''.join(f'<tr><td>{s["code"]}</td><td>{escape(s["title"])}</td><td>{"PASS" if s["passed"] else "FAIL"}</td><td><a href="{s["code"]}.log">Лог</a></td></tr>' for s in scenarios)
    file_rows = ''.join(f'<tr><td>{escape(Path(f["filename"]).relative_to(ROOT))}</td><td>{f["summary"]["lines"]["covered"]} / {f["summary"]["lines"]["count"]}</td><td>{f["summary"]["lines"]["percent"]:.2f}%</td><td>{f["summary"]["functions"]["covered"]} / {f["summary"]["functions"]["count"]}</td></tr>' for f in files)
    classes = ''.join('<tr>' + ''.join(f'<td>{escape(cell)}</td>' for cell in row) + '</tr>' for row in class_rows)
    body = f'''<!doctype html><html lang="ru"><meta charset="utf-8"><title>Проверка симулятора банкомата</title>
<style>body{{font:16px/1.6 system-ui,sans-serif;max-width:1120px;margin:40px auto;padding:0 24px;color:#18362a;background:#fafcf9}}h1,h2{{line-height:1.2}}table{{border-collapse:collapse;width:100%;margin:16px 0 32px}}td,th{{border:1px solid #c5d5ca;padding:8px 12px;text-align:left}}th{{background:#e8f0e9}}a{{color:#17643b}}code{{background:#e8f0e9}}.stats{{font-size:22px;border-left:5px solid #22824b;padding:12px 20px}}details{{margin:20px 0}}</style>
<h1>Симулятор банкомата — отчёт о проверке</h1><p>Сформировано: {timestamp}. Результаты получены запуском CTest, консольных сценариев и LLVM, описания классов — из Doxygen XML.</p>
<div class="stats">Тесты: {len(cases)-failures-skipped}/{len(cases)} · Сценарии: {len(scenarios)-scenario_failures}/{len(scenarios)} · Строки: {line_percent:.2f}% · Функции: {functions_covered}/{functions} · Ветви: {branch_percent:.2f}%</div>
<h2>Что проверялось</h2><p>Баланс, купюры и подбор выдачи, подтверждение и отмена, отказы и переполнение, PIN и блокировка, права ролей, несколько клиентов/счетов/карт, журнал и чеки, сохранение, повреждённые файлы и откат при сбое записи. SDL-тесты проходят все 25 экранов через реальные события мыши и клавиатуры и рисуют кадры программным рендерером.</p>
<h2>Границы проверки</h2><p>Покрытие включает собственные C++-файлы модели, контроллера, SDL-рисования и обеих точек входа. Тестовый код, Google Test, SDL и стандартная библиотека исключены. Процент строк не равен проценту всех возможных сценариев; непокрытые строки и ветви видны в подробном отчёте. Оконная интеграция проверена с SDL dummy driver, внешний вид — по сохранённым кадрам; реальные ОС и драйверы требуют отдельного ручного прогона. Одновременная работа нескольких процессов с одним файлом состояния не поддерживается.</p>
<p><a href="coverage/index.html">Построчное покрытие LLVM</a> · <a href="../docs/html/index.html">HTML Doxygen</a> · <a href="junit.xml">JUnit XML</a> · <a href="tests.log">Лог тестов</a> · <a href="coverage.txt">Сводка покрытия</a> · <a href="coverage-warnings.log">Диагностика LLVM</a></p>
<h2>Покрытие по файлам</h2><table><tr><th>Файл</th><th>Строки</th><th>Покрытие строк</th><th>Функции</th></tr>{file_rows}</table>
<h2>Сквозные консольные сценарии</h2><table><tr><th>ID</th><th>Сценарий</th><th>Результат</th><th>Подробности</th></tr>{scenario_rows}</table>
<h2>Модель и Doxygen</h2><p>Transaction — абстрактный класс. DepositTransaction и WithdrawTransaction переопределяют apply(). ATM::execute вызывает их через const Transaction&amp;, выбирая алгоритм по фактическому типу. Паттерн «Команда» отделяет исполнение операции от авторизации, журнала и сохранения.</p><table><tr><th>Класс</th><th>Описание из Doxygen</th><th>Базовый класс</th></tr>{classes}</table>
<details><summary>Все тесты ({len(cases)})</summary><table><tr><th>Тест</th><th>Результат</th></tr>{test_rows}</table></details>
<p>Воспроизведение: <code>cmake --build build_quality --target report</code>. Учебные данные: карта 0001, PIN 1234; администратор 123. Для отчёта используются временные данные, пользовательский файл не меняется.</p></html>'''
    (report / 'report.html').write_text(body, encoding='utf-8')
    markdown = f'# Отчёт о проверке банкомата\n\nДата: {timestamp}\n\nТесты: {len(cases)-failures-skipped}/{len(cases)}. Сценарии: {len(scenarios)-scenario_failures}/{len(scenarios)}. Покрытие строк: {line_percent:.2f}% ({line_covered}/{line_count}). Функции: {functions_covered}/{functions}.\n\nПодробный отчёт: [report.html](report.html). Документация: [Doxygen](../docs/html/index.html). Построчные данные: [LLVM](coverage/index.html).\n\n'
    markdown += '\n'.join(f'- {s["code"]}: {s["title"]} — {"PASS" if s["passed"] else "FAIL"}' for s in scenarios)
    (report / 'report.md').write_text(markdown + '\n', encoding='utf-8')
    # Keep one small, reviewable evidence file in the repo; full HTML/LLVM/Doxygen stay in build.
    evidence = ROOT / 'reports'
    evidence.mkdir(exist_ok=True)
    snapshot = f'# Результаты проверки симулятора банкомата\n\nСформировано: {timestamp}. Файл автоматически создаётся `tools/generate_report.py`.\n\n'
    snapshot += f'- Google Test / CTest: {len(cases)-failures-skipped}/{len(cases)}, пропущено {skipped}.\n- Сквозные сценарии: {len(scenarios)-scenario_failures}/{len(scenarios)}.\n- Строки: {line_percent:.2f}% ({line_covered}/{line_count}).\n- Функции: {functions_covered}/{functions}.\n- Ветви: {branch_percent:.2f}% ({branches_covered}/{branches}).\n\n'
    snapshot += 'Покрытие включает собственные C++-файлы, включая консоль, контроллер и SDL-рисование; тесты и зависимости исключены. Процент строк не гарантирует проверку всех возможных комбинаций. Оконный запуск проверяется SDL dummy driver. Все 25 экранов проходят события мыши и клавиатуры. Реальные ОС/драйверы и одновременная работа с одним файлом состояния не входят в автоматическую проверку.\n\n'
    snapshot += 'Полные артефакты после генерации: `build_quality/report/report.html`, `build_quality/docs/html/index.html`, `build_quality/quality_artifacts.zip`.\n\n## Покрытие по файлам\n\n| Файл | Строки | Процент | Функции |\n|---|---:|---:|---:|\n'
    for file in files:
        stats = file['summary']
        snapshot += f'| {Path(file["filename"]).relative_to(ROOT)} | {stats["lines"]["covered"]}/{stats["lines"]["count"]} | {stats["lines"]["percent"]:.2f}% | {stats["functions"]["covered"]}/{stats["functions"]["count"]} |\n'
    snapshot += '\n## Сценарии\n\n' + '\n'.join(f'- {s["code"]}: {s["title"]} — {"PASS" if s["passed"] else "FAIL"}.' for s in scenarios)
    snapshot += '\n\n## Классы из Doxygen XML\n\n| Класс | Назначение | Базовый класс |\n|---|---|---|\n'
    snapshot += '\n'.join('| ' + ' | '.join(row) + ' |' for row in class_rows)
    snapshot += '\n\n## Тесты\n\n' + '\n'.join('- `' + case.attrib.get('name', '') + '` — ' + ('FAIL' if case.find('failure') is not None or case.find('error') is not None else ('SKIPPED' if case.find('skipped') is not None else 'PASS')) for case in cases)
    (evidence / 'verification.md').write_text(snapshot + '\n', encoding='utf-8')
    archive = build / 'quality_artifacts.zip'
    with zipfile.ZipFile(archive, 'w', compression=zipfile.ZIP_DEFLATED) as bundle:
        for directory in (report, build / 'docs'):
            for path in directory.rglob('*'):
                if path.is_file() and raw not in path.parents:
                    bundle.write(path, path.relative_to(build))
    print(json.dumps(metrics, ensure_ascii=False, indent=2))
    print('Report:', report / 'report.html')
    print('Archive:', archive)
    if not tests_ok or failures or skipped or scenario_failures or line_percent < args.min_line_coverage:
        for scenario in scenarios:
            if not scenario['passed']:
                print('FAILED SCENARIO:', scenario)
        raise SystemExit('Quality check failed: inspect report and logs')


if __name__ == '__main__':
    main()
