# Smart Banking & ATM Management System

A menu-driven C11 project for the SPL Lab course. It models a local banking/ATM workflow for classroom demonstration and does not connect to real banking services.

## Build and run

```sh
make
./smart_bank
```

Or compile with `cc -std=c11 -Wall -Wextra -Wpedantic -o banking main.c`. Keep `customers.dat`, `transactions.dat`, and `atm.dat` beside the executable to retain the demo data. The admin demo credentials from the guide are **username `admin`**, **PIN `1234`**. New customer account numbers start at 1001; each customer chooses a four-digit PIN.

## Menus

- Main menu: create an account, customer login, admin login, save and exit.
- Customer ATM: balance, deposit, withdrawal, transfer, mini statement, transaction history, change PIN, logout.
- Admin dashboard: account list/search, block or unblock, delete zero-balance account, transaction list, financial report, ATM cash status/restock, save, logout.

Customer login blocks the account after three incorrect PIN attempts. ATM withdrawals enforce the 20,000 Tk daily limit and available cash. Transfers create paired sender and receiver ledger entries. The report totals active/blocked accounts, balances, deposits, withdrawals, transfers, top balance, and ATM cash.

## Data structures and persistence

`DailyLimit` is nested in `Customer`; the program keeps arrays of `Customer` and `Transaction` records plus an `ATM` record. Currency uses whole-Taka `long long` values. Startup loads the three binary `.dat` files with `fread`; save operations use checked `fopen`, `fwrite`, and `fclose` calls.

## Team details

The supplied cover page identifies D. M. Mahruf Hassan (0112620010), Tamirul Islam Prodan (0112620028), and Shahriar Badhan (0112620009). Add these names and IDs to your final submission/report as required by your course.

## Classroom demo sequence

Create two accounts, log into the first and deposit/transfer funds, view its mini statement, then log in as admin to search accounts, test blocking/deletion, view the report, restock the ATM, save, and relaunch to show persistence.

## Limitations

This beginner project stores PINs in local binary files and is not suitable for real financial use. The binary files are local lab data, not a database, and do not include production-grade encryption, concurrency control, or crash recovery.
