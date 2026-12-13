CREATE TABLE metadata (
    id INTEGER PRIMARY KEY CHECK (id = 1),
    revision INTEGER NOT NULL CHECK (revision >= 0),
    next_operation TEXT NOT NULL
);
CREATE TABLE clients (
    number TEXT PRIMARY KEY NOT NULL,
    name TEXT NOT NULL
);
CREATE TABLE accounts (
    number TEXT PRIMARY KEY NOT NULL,
    client_number TEXT NOT NULL REFERENCES clients(number),
    balance INTEGER NOT NULL CHECK (balance BETWEEN 0 AND 2147483647)
);
CREATE TABLE cards (
    number TEXT PRIMARY KEY NOT NULL,
    account_number TEXT NOT NULL REFERENCES accounts(number),
    pin TEXT NOT NULL CHECK (length(pin) = 4 AND pin NOT GLOB '*[^0-9]*'),
    failed_attempts INTEGER NOT NULL CHECK (failed_attempts BETWEEN 0 AND 3),
    UNIQUE (number, account_number)
);
CREATE TABLE cassettes (
    denomination INTEGER PRIMARY KEY CHECK (denomination IN (100, 500, 1000)),
    note_count INTEGER NOT NULL CHECK (note_count BETWEEN 0 AND 2147483647)
);
CREATE TABLE operations (
    number TEXT PRIMARY KEY NOT NULL,
    account_number TEXT NOT NULL REFERENCES accounts(number),
    card_number TEXT NOT NULL,
    type TEXT NOT NULL CHECK (type IN ('Deposit', 'Withdraw')),
    amount INTEGER NOT NULL,
    result TEXT NOT NULL CHECK (result IN ('Success', 'Cancelled', 'Rejected')),
    message TEXT NOT NULL,
    balance_after INTEGER NOT NULL CHECK (balance_after BETWEEN 0 AND 2147483647),
    FOREIGN KEY (card_number, account_number) REFERENCES cards(number, account_number)
);
PRAGMA user_version = 1;
