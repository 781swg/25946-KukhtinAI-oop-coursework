# Результаты проверки симулятора банкомата

Сформировано: 2026-12-10T07:59:01+07:00. Файл автоматически создаётся `tools/generate_report.py`.

- Google Test / CTest: 58/58, пропущено 0.
- Сквозные сценарии: 14/14.
- Строки: 98.94% (1399/1414).
- Функции: 154/154.
- Ветви: 90.20% (994/1102).

Покрытие включает собственные C++-файлы, включая консоль, контроллер и SDL-рисование; тесты и зависимости исключены. Процент строк не гарантирует проверку всех возможных комбинаций. Оконный запуск проверяется SDL dummy driver. Все 25 экранов проходят события мыши и клавиатуры. Реальные ОС/драйверы и одновременная работа с одним файлом состояния не входят в автоматическую проверку.

Полные артефакты после генерации: `build_quality/report/report.html`, `build_quality/docs/html/index.html`, `build_quality/quality_artifacts.zip`.

## Покрытие по файлам

| Файл | Строки | Процент | Функции |
|---|---:|---:|---:|
| account.cpp | 23/23 | 100.00% | 3/3 |
| account.h | 8/8 | 100.00% | 5/5 |
| atm.cpp | 198/203 | 97.54% | 34/34 |
| atm_interface.cpp | 275/275 | 100.00% | 32/32 |
| atm_interface.h | 14/14 | 100.00% | 14/14 |
| atm_mockup.cpp | 43/43 | 100.00% | 1/1 |
| atm_view.cpp | 382/387 | 98.71% | 9/9 |
| bank.cpp | 159/161 | 98.76% | 14/14 |
| bank.h | 3/3 | 100.00% | 3/3 |
| card.h | 21/21 | 100.00% | 7/7 |
| cash_cassette.h | 7/7 | 100.00% | 3/3 |
| client.h | 7/7 | 100.00% | 3/3 |
| main.cpp | 187/190 | 98.42% | 7/7 |
| operation.h | 22/22 | 100.00% | 9/9 |
| transaction.cpp | 44/44 | 100.00% | 4/4 |
| transaction.h | 6/6 | 100.00% | 6/6 |

## Сценарии

- S01: Клиент: баланс, внесение, снятие, история, кассеты, чек — PASS.
- S02: Перезапуск сохраняет баланс и историю — PASS.
- S03: Администратор: клиенты, счета, карты, реестры, кассеты — PASS.
- S04: Новый счёт изолирован от учебного — PASS.
- S05: Отмена внесения и снятия; неверный формат; отказ и чек отказа — PASS.
- S06: Ошибки административных форм не создают объектов — PASS.
- S07: Неизвестная карта и возврат до PIN — PASS.
- S08: Блокировка карты после трёх ошибок PIN — PASS.
- S09: Блокировка сохраняется, другая карта продолжает работать — PASS.
- S10: Повреждённый файл не заменяется учебными данными — PASS.
- S11: Конец ввода безопасно завершает обслуживание — PASS.
- S12: SDL: создание окна, один кадр и штатное закрытие — PASS.
- S13: SDL: ошибка загрузки состояния корректно завершает запуск — PASS.
- S14: Запуск с путём состояния по умолчанию — PASS.

## Классы из Doxygen XML

| Класс | Назначение | Базовый класс |
|---|---|---|
| Account | Счёт клиента: целочисленный баланс и журнал результатов операций. | — |
| ATM | Банкомат: авторизация, права, транзакции и сохранение единого снимка. | — |
| ATMInterface | Контроллер графического интерфейса, независимый от SDL. Все изменения проходят через ATM. Состояния проверяются перед действиями, поэтому скрытая кнопка не позволяет обойти авторизацию или подтверждение. | — |
| Bank | Банк: владеет реестрами и проверяет связи при загрузке. | — |
| Card | Учебная карта: один счёт, PIN и независимый счётчик ошибок. | — |
| CashCassette | Кассета с одним номиналом и неотрицательным количеством купюр. | — |
| Client | Клиент банка; может владеть несколькими счетами. | — |
| DepositTransaction | Внесение купюр: увеличивает баланс и содержимое кассет. | Transaction |
| Operation | Запись результата операции и данные неизменяемого чека. | — |
| Transaction | Абстрактная банковская транзакция (паттерн «Команда»). ATM вызывает apply() через ссылку на базовый класс. Наследники определяют проверки и изменение денег; журнал и сохранение остаются ответственностью ATM. | — |
| WithdrawTransaction | Снятие: проверяет остатки и подбирает точный набор купюр. | Transaction |

## Тесты

- `ATMTest.DepositUpdatesNotesAndBalance` — PASS
- `ATMTest.WithdrawUpdatesBothBalances` — PASS
- `ATMTest.CancelledOperationsKeepMoneyUnchanged` — PASS
- `ATMTest.InvalidOperationsAreRecordedWithoutChangingMoney` — PASS
- `ATMTest.OverflowDoesNotChangeMoney` — PASS
- `ATMTest.CardReturnEndsSessionButKeepsHistory` — PASS
- `ATMTest.WrongAndDuplicateCardsAreRejected` — PASS
- `ATMTest.ReturningCardDoesNotResetPINBlock` — PASS
- `ATMTest.SuccessfulPINResetsErrorCount` — PASS
- `ATMTest.InsufficientCashAndImpossibleNotesAreDifferentFailures` — PASS
- `ATMTest.CanUseSmallerNotesInsteadOfThousands` — PASS
- `ATMTest.EveryRepresentableSmallAmountCanBeDispensed` — PASS
- `ATMTest.AdministratorActionsRequireSeparateLogin` — PASS
- `ATMTest.SeveralClientsAndAccountsAreIndependent` — PASS
- `ATMTest.CardsForSameAccountShareBalanceButHaveIndependentPINBlocks` — PASS
- `ATMTest.ReplenishmentDoesNotCreateAccountMoney` — PASS
- `ATMTest.FailedCreationDoesNotConsumeNumbers` — PASS
- `StateTest.RestartRestoresAccountsCashHistoryAndCardBlocking` — PASS
- `StateTest.ReceiptKeepsOriginalBalanceAndDoesNotContainPIN` — PASS
- `StateTest.WriteFailureRollsBackMoneyHistoryAndCreation` — PASS
- `StateTest.CorruptFileIsNotSilentlyReplacedWithDemoData` — PASS
- `StateTest.MissingPrimaryRecoversBackup` — PASS
- `StateTest.MalformedReferencesAndTruncatedFileAreRejected` — PASS
- `InterfaceTest.LoginBalanceAndCardReturn` — PASS
- `InterfaceTest.UnknownCardAndEmptyInputDoNotEnterSession` — PASS
- `InterfaceTest.ThreeWrongPINsBlockCard` — PASS
- `InterfaceTest.IncompletePINDoesNotUseAnAttempt` — PASS
- `InterfaceTest.NumericInputHasLimitsAndCanBeEdited` — PASS
- `InterfaceTest.DepositChangesMoneyOnlyAfterConfirmation` — PASS
- `InterfaceTest.DepositCanBeCancelledWithoutChangingMoney` — PASS
- `InterfaceTest.WithdrawalUsesBackendAndShowsIssuedNotes` — PASS
- `InterfaceTest.RejectedWithdrawalShowsErrorAndPreservesBalance` — PASS
- `InterfaceTest.CancelWithdrawalAndStartAnotherSession` — PASS
- `InterfaceTest.ControlsFromOtherScreensCannotChangeMoney` — PASS
- `InterfaceTest.DifferentCardsShowTheirOwnAccount` — PASS
- `InterfaceStorage.ChangesSurviveRestartAndFileErrorsAreShown` — PASS
- `Model.AccountValidationAndMoneyLimits` — PASS
- `Model.CardAndClientValidation` — PASS
- `Model.OperationValidationAndReceiptMask` — PASS
- `Model.PolymorphicTransactionsExecuteDifferentMoneyAlgorithms` — PASS
- `Model.BankRoundTripAndConstLookup` — PASS
- `Model.BankRejectsMalformedSectionsAndReferences` — PASS
- `Model.HistoryLimitsAreCheckedBeforeMutation` — PASS
- `Scenario.AdministratorCreatesTwoAccountsThenClientsUseThemAcrossRestart` — PASS
- `Scenario.GraphicalHistoryPaginationAndReceiptExport` — PASS
- `Scenario.RoleIsolationAndHiddenControlsCannotCreateOrMoveMoney` — PASS
- `Scenario.InvalidAdminFormsCanBeCorrectedAndPINNeverAppearsInResult` — PASS
- `Scenario.ReplenishmentCancellationAndWriteFailureDoNotCreateMoney` — PASS
- `Scenario.InputBoundsAndNoteLimitsDoNotOverflow` — PASS
- `Scenario.ReceiptCannotOverwriteStateAndExportFailuresAreVisible` — PASS
- `Scenario.StateHeaderCashAndBackupValidation` — PASS
- `Scenario.LongSequencePreservesCashAndAccountConservation` — PASS
- `Scenario.ExhaustedOperationNumbersAndInvalidBackupDoNotChangeState` — PASS
- `View.AllScreensUseRealSDLButtonsAndKeyboard` — PASS
- `View.InvalidClicksAndKeyboardCancelLeaveMoneyUnchanged` — PASS
- `View.CardAndNoteDraggingAndTakingCashUseTheSameBankingModel` — PASS
- `View.ClickWithoutDraggingAndLostFocusNeverDuplicateNotes` — PASS
- `View.UnicodeInputKeepsWholeLettersAtTheLengthLimit` — PASS
