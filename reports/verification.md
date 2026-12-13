# Результаты проверки симулятора банкомата

Сформировано: 2026-12-13T17:53:19+07:00. Файл автоматически создаётся `tools/generate_report.py`.

- Google Test / CTest: 60/60, пропущено 0.
- Сквозные сценарии: 14/14.
- Строки: 98.79% (1557/1576).
- Функции: 172/172.
- Ветви: 88.18% (1044/1184).

Покрытие включает собственные C++-файлы, включая консоль, контроллер и SDL-рисование; тесты и зависимости исключены. Процент строк не гарантирует проверку всех возможных комбинаций. Оконный запуск проверяется SDL dummy driver. Все 25 экранов проходят события мыши и клавиатуры. Реальные ОС/драйверы и одновременная работа с одним файлом состояния не входят в автоматическую проверку.

Полные артефакты после генерации: `build_quality/report/report.html`, `build_quality/docs/html/index.html`, `build_quality/quality_artifacts.zip`.

## Покрытие по файлам

| Файл | Строки | Процент | Функции |
|---|---:|---:|---:|
| app/atm_mockup.cpp | 43/43 | 100.00% | 1/1 |
| app/atm_view.cpp | 382/387 | 98.71% | 9/9 |
| app/main.cpp | 187/190 | 98.42% | 7/7 |
| my_lib/account.cpp | 23/23 | 100.00% | 3/3 |
| my_lib/account.h | 8/8 | 100.00% | 5/5 |
| my_lib/atm.cpp | 147/147 | 100.00% | 33/33 |
| my_lib/atm_interface.cpp | 275/275 | 100.00% | 32/32 |
| my_lib/atm_interface.h | 14/14 | 100.00% | 14/14 |
| my_lib/bank.cpp | 142/144 | 98.61% | 13/13 |
| my_lib/bank.h | 3/3 | 100.00% | 3/3 |
| my_lib/card.h | 17/17 | 100.00% | 6/6 |
| my_lib/cash_cassette.h | 7/7 | 100.00% | 3/3 |
| my_lib/client.h | 7/7 | 100.00% | 3/3 |
| my_lib/operation.h | 22/22 | 100.00% | 9/9 |
| my_lib/sqlite_store.cpp | 230/239 | 96.23% | 21/21 |
| my_lib/transaction.cpp | 44/44 | 100.00% | 4/4 |
| my_lib/transaction.h | 6/6 | 100.00% | 6/6 |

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
| Account | holds a client account with a balance and history | — |
| ATM | runs the atm sessions and saves the bank and cash state | — |
| ATMInterface | manages atm screens and sends user actions to the bank model | — |
| Bank | holds the bank records and checks their links when loading | — |
| Card | links a client card to an account and tracks failed pin tries | — |
| CashCassette | holds a note value and a count of the notes | — |
| Client | holds the number and name of a bank client | — |
| DepositTransaction | adds confirmed notes to the account balance and cassettes | Transaction |
| Operation | keeps the result and receipt data for one bank operation | — |
| SQLiteStore | saves the bank and cash state in a local sqlite database | — |
| Transaction | defines the shared steps for a bank operation | — |
| WithdrawTransaction | checks the withdrawal and picks notes for the exact amount | Transaction |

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
- `StateTest.LegacyBackupIsImportedOnlyOnce` — PASS
- `StateTest.MalformedReferencesAndTruncatedFileAreRejected` — PASS
- `StateTest.StaleInstancesDoNotOverwriteNewData` — PASS
- `StateTest.NamesWithQuotesAndUnicodeSurviveStorage` — PASS
- `Model.AccountValidationAndMoneyLimits` — PASS
- `Model.CardAndClientValidation` — PASS
- `Model.OperationValidationAndReceiptMask` — PASS
- `Model.PolymorphicTransactionsExecuteDifferentMoneyAlgorithms` — PASS
- `Model.BankRecordAndConstLookup` — PASS
- `Model.BankRejectsMalformedSectionsAndReferences` — PASS
- `Model.HistoryLimitsAreCheckedBeforeMutation` — PASS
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
- `Scenario.AdministratorCreatesTwoAccountsThenClientsUseThemAcrossRestart` — PASS
- `Scenario.GraphicalHistoryPaginationAndReceiptExport` — PASS
- `Scenario.RoleIsolationAndHiddenControlsCannotCreateOrMoveMoney` — PASS
- `Scenario.InvalidAdminFormsCanBeCorrectedAndPINNeverAppearsInResult` — PASS
- `Scenario.ReplenishmentCancellationAndWriteFailureDoNotCreateMoney` — PASS
- `Scenario.InputBoundsAndNoteLimitsDoNotOverflow` — PASS
- `Scenario.ReceiptCannotOverwriteStateAndExportFailuresAreVisible` — PASS
- `Scenario.InvalidDatabaseVersionOrCashCannotBeLoaded` — PASS
- `Scenario.LongSequencePreservesCashAndAccountConservation` — PASS
- `Scenario.ExhaustedOperationNumbersDoNotChangeState` — PASS
- `View.AllScreensUseRealSDLButtonsAndKeyboard` — PASS
- `View.InvalidClicksAndKeyboardCancelLeaveMoneyUnchanged` — PASS
- `View.CardAndNoteDraggingAndTakingCashUseTheSameBankingModel` — PASS
- `View.ClickWithoutDraggingAndLostFocusNeverDuplicateNotes` — PASS
- `View.UnicodeInputKeepsWholeLettersAtTheLengthLimit` — PASS
