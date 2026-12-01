/* Smart Banking & ATM Management System - CSE 112 SPL Lab project.
 * Classroom simulation only; it does not connect to real banking systems.
 */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CUSTOMER_FILE "customers.dat"
#define TRANSACTION_FILE "transactions.dat"
#define ATM_FILE "atm.dat"
#define MAX_CUSTOMERS 500
#define MAX_TRANSACTIONS 5000
#define NAME_LEN 50
#define PHONE_LEN 20
#define PIN_LEN 5
#define TYPE_LEN 20
#define DATE_LEN 20
#define DAILY_LIMIT 20000LL
#define LOW_BALANCE_ALERT 500LL
#define SUSPICIOUS_TRANSFER_LIMIT 50000LL
#define INITIAL_ATM_CASH 1000000LL

typedef long long Money;
typedef struct { Money withdrawnToday; char withdrawalDate[DATE_LEN]; } DailyLimit;
typedef struct {
    int accountNumber;
    char name[NAME_LEN], phone[PHONE_LEN], pin[PIN_LEN];
    Money balance;
    int isBlocked;
    DailyLimit limitInfo;
} Customer;
typedef struct {
    int transactionID, accountNumber, relatedAccount;
    char type[TYPE_LEN];
    Money amount;
    char timestamp[DATE_LEN];
} Transaction;
typedef struct { Money cashBalance; } ATM;

static Customer customers[MAX_CUSTOMERS];
static Transaction transactions[MAX_TRANSACTIONS];
static size_t customerCount, transactionCount;
static int nextAccountNumber=1001, nextTransactionID=1;
static ATM atm={INITIAL_ATM_CASH};

static void readLine(const char *prompt,char *out,size_t size) {
    printf("%s",prompt);
    if (!fgets(out,(int)size,stdin)) { out[0]='\0'; return; }
    size_t n=strlen(out);
    if(n && out[n-1]=='\n') out[n-1]='\0';
    else { int ch; while((ch=getchar())!='\n' && ch!=EOF){} }
}
static int readInt(const char *prompt,int min,int max) {
    char s[128],extra; int value;
    for(;;) { readLine(prompt,s,sizeof s);
        if(sscanf(s," %d %c",&value,&extra)==1 && value>=min && value<=max) return value;
        puts("Invalid input. Enter a whole number in the allowed range.");
    }
}
static Money readMoney(const char *prompt,int allowZero) {
    char s[128],extra; long long value;
    for(;;) { readLine(prompt,s,sizeof s);
        if(sscanf(s," %lld %c",&value,&extra)==1 && value>=(allowZero?0:1) && value<=LLONG_MAX/4) return value;
        puts(allowZero?"Enter a valid non-negative whole-Taka amount.":"Enter a valid positive whole-Taka amount.");
    }
}
static void readRequired(const char *prompt,char *out,size_t size) {
    do { readLine(prompt,out,size); if(!out[0]) puts("This field cannot be empty."); } while(!out[0]);
}
static int validPin(const char *pin) {
    if(strlen(pin)!=4) return 0;
    for(int i=0;i<4;i++) if(!isdigit((unsigned char)pin[i])) return 0;
    return 1;
}
static void today(char out[DATE_LEN]) {
    time_t now=time(NULL); struct tm *t=localtime(&now);
    if(t) strftime(out,DATE_LEN,"%Y-%m-%d",t); else strcpy(out,"1970-01-01");
}
static void stamp(char out[DATE_LEN]) {
    time_t now=time(NULL); struct tm *t=localtime(&now);
    if(t) strftime(out,DATE_LEN,"%Y-%m-%d %H:%M",t); else strcpy(out,"unknown");
}
static int findCustomerIndex(int number) {
    for(size_t i=0;i<customerCount;i++) if(customers[i].accountNumber==number) return (int)i;
    return -1;
}
static int writeBinary(const char *path,const void *data,size_t count,size_t size) {
    FILE *f=fopen(path,"wb");
    if(!f){ perror(path); return 0; }
    int ok=(count==0 || fwrite(data,size,count,f)==count);
    if(fclose(f)!=0) ok=0;
    if(!ok) fprintf(stderr,"Error writing %s.\n",path);
    return ok;
}
static void saveCustomers(void){ (void)writeBinary(CUSTOMER_FILE,customers,customerCount,sizeof(Customer)); }
static void saveTransactions(void){ (void)writeBinary(TRANSACTION_FILE,transactions,transactionCount,sizeof(Transaction)); }
static void saveATM(void){ (void)writeBinary(ATM_FILE,&atm,1,sizeof(ATM)); }
static void saveAll(void){ saveCustomers(); saveTransactions(); saveATM(); puts("Save complete."); }
static void readBinary(const char *path,void *data,size_t capacity,size_t size,size_t *count) {
    FILE *f=fopen(path,"rb"); if(!f) { if(errno!=ENOENT) perror(path); return; }
    size_t n=fread(data,size,capacity,f);
    int bad=ferror(f); int extra=fgetc(f)!=EOF;
    if(fclose(f)!=0) bad=1;
    if(bad || extra) { fprintf(stderr,"Warning: %s is damaged or exceeds capacity; starting that data set empty.\n",path); memset(data,0,capacity*size); *count=0; return; }
    *count=n;
}
static void loadData(void) {
    readBinary(CUSTOMER_FILE,customers,MAX_CUSTOMERS,sizeof(Customer),&customerCount);
    readBinary(TRANSACTION_FILE,transactions,MAX_TRANSACTIONS,sizeof(Transaction),&transactionCount);
    size_t one=0; readBinary(ATM_FILE,&atm,1,sizeof(ATM),&one);
    if(!one) atm.cashBalance=INITIAL_ATM_CASH;
    for(size_t i=0;i<customerCount;i++) if(customers[i].accountNumber>=nextAccountNumber) nextAccountNumber=customers[i].accountNumber+1;
    for(size_t i=0;i<transactionCount;i++) if(transactions[i].transactionID>=nextTransactionID) nextTransactionID=transactions[i].transactionID+1;
}
static void addTransaction(int account,int related,const char *type,Money amount) {
    if(transactionCount>=MAX_TRANSACTIONS){ puts("Transaction history is full; cannot process this operation."); return; }
    Transaction *t=&transactions[transactionCount++]; memset(t,0,sizeof *t);
    t->transactionID=nextTransactionID++; t->accountNumber=account; t->relatedAccount=related;
    snprintf(t->type,sizeof t->type,"%s",type); t->amount=amount; stamp(t->timestamp);
}
static void showCustomer(const Customer *c) {
    printf("%-8d %-24s %-17s %10lld Tk  %s\n",c->accountNumber,c->name,c->phone,c->balance,c->isBlocked?"BLOCKED":"ACTIVE");
}
static int authenticateCustomer(int index) {
    Customer *c=&customers[index];
    if(c->isBlocked){ puts("This account is blocked. Contact the administrator."); return 0; }
    for(int tries=0;tries<3;tries++) {
        char pin[32]; readLine("Enter 4-digit PIN: ",pin,sizeof pin);
        if(strcmp(pin,c->pin)==0) return 1;
        printf("Incorrect PIN (%d attempt(s) left).\n",2-tries);
    }
    c->isBlocked=1; saveCustomers(); puts("Account blocked after 3 incorrect PIN attempts."); return 0;
}
static int customerLogin(void) {
    int number=readInt("Account number: ",1,INT_MAX),index=findCustomerIndex(number);
    if(index<0){ puts("Account not found."); return -1; }
    return authenticateCustomer(index)?index:-1;
}
static int adminLogin(void) {
    char username[40],pin[40]; readLine("Admin username: ",username,sizeof username); readLine("Admin PIN: ",pin,sizeof pin);
    if(strcmp(username,"admin")==0 && strcmp(pin,"1234")==0) return 1;
    puts("Invalid administrator credentials."); return 0;
}
static void createAccount(void) {
    if(customerCount>=MAX_CUSTOMERS){ puts("Customer storage is full."); return; }
    Customer c; memset(&c,0,sizeof c); c.accountNumber=nextAccountNumber++;
    readRequired("Full name: ",c.name,sizeof c.name); readRequired("Phone number: ",c.phone,sizeof c.phone);
    char pin[32]; do { readLine("Set 4-digit PIN: ",pin,sizeof pin); if(!validPin(pin)) puts("PIN must be exactly four digits."); } while(!validPin(pin));
    memcpy(c.pin,pin,5); c.balance=readMoney("Opening balance (Tk): ",1); today(c.limitInfo.withdrawalDate);
    customers[customerCount++]=c; addTransaction(c.accountNumber,0,"OPEN",c.balance);
    saveCustomers(); saveTransactions(); printf("Account created. Your account number is %d.\n",c.accountNumber);
}
static void depositMoney(Customer *c) {
    if(transactionCount>=MAX_TRANSACTIONS){ puts("Transaction history is full."); return; }
    Money amount=readMoney("Deposit amount (Tk): ",0);
    if(c->balance>LLONG_MAX-amount){ puts("That amount exceeds the account balance limit."); return; }
    c->balance+=amount; addTransaction(c->accountNumber,0,"DEPOSIT",amount); saveCustomers(); saveTransactions();
    printf("Deposit complete. New balance: %lld Tk\n",c->balance);
    if(c->balance<LOW_BALANCE_ALERT) puts("Low-balance alert: balance is below 500 Tk.");
}
static void withdrawMoney(Customer *c,ATM *atmPtr) {
    if(transactionCount>=MAX_TRANSACTIONS){ puts("Transaction history is full."); return; }
    char date[DATE_LEN]; today(date);
    if(strcmp(date,c->limitInfo.withdrawalDate)!=0){ c->limitInfo.withdrawnToday=0; strcpy(c->limitInfo.withdrawalDate,date); }
    Money amount=readMoney("Withdrawal amount (Tk): ",0);
    if(amount>c->balance){ puts("Insufficient account balance."); return; }
    if(amount>atmPtr->cashBalance){ puts("ATM has insufficient cash."); return; }
    if(amount>DAILY_LIMIT-c->limitInfo.withdrawnToday){ printf("Daily limit exceeded. Limit: %lld Tk.\n",DAILY_LIMIT); return; }
    c->balance-=amount; c->limitInfo.withdrawnToday+=amount; atmPtr->cashBalance-=amount;
    addTransaction(c->accountNumber,0,"WITHDRAW",amount); saveCustomers(); saveATM(); saveTransactions();
    printf("Withdrawal complete. Remaining balance: %lld Tk\n",c->balance);
    if(c->balance<LOW_BALANCE_ALERT) puts("Low-balance alert: balance is below 500 Tk.");
}
static void transferMoney(Customer *sender,Customer *receiver) {
    if(transactionCount+2>MAX_TRANSACTIONS){ puts("Transaction history is full."); return; }
    Money amount=readMoney("Transfer amount (Tk): ",0);
    if(amount>sender->balance){ puts("Insufficient account balance."); return; }
    if(receiver->balance>LLONG_MAX-amount){ puts("Receiver balance limit exceeded."); return; }
    sender->balance-=amount; receiver->balance+=amount;
    addTransaction(sender->accountNumber,receiver->accountNumber,"TRANSFER_OUT",amount);
    addTransaction(receiver->accountNumber,sender->accountNumber,"TRANSFER_IN",amount);
    saveCustomers(); saveTransactions(); puts("Transfer complete.");
    if(amount>=SUSPICIOUS_TRANSFER_LIMIT) puts("Large-transfer alert: this transfer is 50,000 Tk or more.");
    if(sender->balance<LOW_BALANCE_ALERT) puts("Low-balance alert: sender balance is below 500 Tk.");
}
static void changePIN(Customer *c) {
    char old[32],pin[32]; readLine("Current PIN: ",old,sizeof old);
    if(strcmp(old,c->pin)){ puts("Incorrect PIN."); return; }
    do { readLine("New 4-digit PIN: ",pin,sizeof pin); if(!validPin(pin)) puts("PIN must be exactly four digits."); } while(!validPin(pin));
    memcpy(c->pin,pin,5); saveCustomers(); puts("PIN changed.");
}
static void showHistoryFor(int account,int limit) {
    int shown=0;
    for(size_t i=transactionCount;i>0;i--) if(transactions[i-1].accountNumber==account) {
        Transaction *t=&transactions[i-1];
        printf("#%-4d %-14s %8lld Tk  related:%-6d %s\n",t->transactionID,t->type,t->amount,t->relatedAccount,t->timestamp);
        if(++shown>=limit) break;
    }
    if(!shown) puts("No transactions found.");
}
static void viewMiniStatement(const Customer *c){ showHistoryFor(c->accountNumber,5); }
static void viewAllCustomerTransactions(const Customer *c){ showHistoryFor(c->accountNumber,INT_MAX); }
static void customerMenu(int index) {
    Customer *c=&customers[index]; int choice;
    do {
        puts("\n========== CUSTOMER ATM ==========");
        puts("1. Check balance (View)\n2. Deposit money\n3. Withdraw money\n4. Transfer money\n5. Mini statement\n6. Full transaction history\n7. Change PIN\n8. Logout");
        choice=readInt("Enter choice: ",1,8);
        switch(choice){
            case 1: printf("Available balance: %lld Tk\n",c->balance); if(c->balance<LOW_BALANCE_ALERT) puts("Low-balance alert: balance is below 500 Tk."); break;
            case 2: depositMoney(c); break;
            case 3: withdrawMoney(c,&atm); break;
            case 4: { int number=readInt("Receiver account number: ",1,INT_MAX),j=findCustomerIndex(number);
                if(j<0) puts("Account not found."); else if(j==index) puts("Choose a different receiver account."); else if(customers[j].isBlocked) puts("Receiver account is blocked."); else transferMoney(c,&customers[j]); break; }
            case 5: viewMiniStatement(c); break; case 6: viewAllCustomerTransactions(c); break;
            case 7: changePIN(c); break; case 8: puts("Logged out."); break;
        }
    } while(choice!=8);
}
static void listCustomers(void) {
    puts("\nACCOUNT  CUSTOMER                 PHONE              BALANCE      STATUS");
    if(!customerCount) puts("No customer accounts.");
    for(size_t i=0;i<customerCount;i++) showCustomer(&customers[i]);
}
static void searchAccount(void) {
    int number=readInt("Account number: ",1,INT_MAX),i=findCustomerIndex(number);
    if(i<0) puts("Account not found."); else showCustomer(&customers[i]);
}
static void setAccountBlockStatus(void) {
    int number=readInt("Account number: ",1,INT_MAX),i=findCustomerIndex(number);
    if(i<0){ puts("Account not found."); return; }
    printf("Current status: %s\n",customers[i].isBlocked?"BLOCKED":"ACTIVE");
    customers[i].isBlocked=readInt("Set status (0=active, 1=blocked): ",0,1); saveCustomers(); puts("Account status updated.");
}
static void deleteAccount(void) {
    int number=readInt("Account number: ",1,INT_MAX),i=findCustomerIndex(number);
    if(i<0){ puts("Account not found."); return; }
    if(customers[i].balance!=0){ puts("Cannot delete an account with a non-zero balance."); return; }
    char answer[8]; readLine("Delete this zero-balance account? (y/N): ",answer,sizeof answer);
    if(tolower((unsigned char)answer[0])!='y') return;
    for(size_t j=(size_t)i+1;j<customerCount;j++) customers[j-1]=customers[j];
    customerCount--; saveCustomers(); puts("Account deleted.");
}
static void viewAllTransactions(void) {
    for(size_t i=0;i<transactionCount;i++) { Transaction *t=&transactions[i];
        printf("#%-4d account:%-6d %-14s %8lld Tk related:%-6d %s\n",t->transactionID,t->accountNumber,t->type,t->amount,t->relatedAccount,t->timestamp);
    }
    if(!transactionCount) puts("No transactions found.");
}
static void generateReport(void) {
    size_t blocked=0; Money total=0,dep=0,wd=0,transfers=0,highest=-1; int top=-1;
    for(size_t i=0;i<customerCount;i++){ if(customers[i].isBlocked) blocked++; if(customers[i].balance>LLONG_MAX-total) total=LLONG_MAX; else total+=customers[i].balance; if(customers[i].balance>highest){ highest=customers[i].balance; top=customers[i].accountNumber; } }
    for(size_t i=0;i<transactionCount;i++){ Transaction *t=&transactions[i]; if(strcmp(t->type,"DEPOSIT")==0 || strcmp(t->type,"OPEN")==0) dep+=t->amount; else if(strcmp(t->type,"WITHDRAW")==0) wd+=t->amount; else if(strcmp(t->type,"TRANSFER_OUT")==0) transfers+=t->amount; }
    printf("\n========== FINANCIAL REPORT ==========\nAccounts: %zu | Active: %zu | Blocked: %zu\n",customerCount,customerCount-blocked,blocked);
    printf("Total customer balance: %lld Tk\nDeposits incl. opening: %lld Tk\nWithdrawals: %lld Tk\nTransfers: %lld Tk\n",total,dep,wd,transfers);
    if(top>=0) printf("Highest balance: account %d with %lld Tk\n",top,highest);
    printf("ATM cash: %lld Tk\n",atm.cashBalance);
}
static void restockATM(void) {
    Money amount=readMoney("Restock amount (Tk): ",0);
    if(atm.cashBalance>LLONG_MAX-amount){ puts("ATM cash balance limit exceeded."); return; }
    atm.cashBalance+=amount; saveATM(); printf("ATM restocked. Cash available: %lld Tk\n",atm.cashBalance);
}
static void adminMenu(void) {
    int choice;
    do {
        puts("\n========== ADMIN DASHBOARD ==========");
        puts("1. View all accounts\n2. Search account\n3. Block / unblock account\n4. Delete customer account\n5. View all transactions\n6. Generate financial report\n7. Check ATM cash\n8. Restock ATM cash\n9. Save all data\n10. Logout");
        choice=readInt("Enter choice: ",1,10);
        switch(choice){ case 1:listCustomers();break; case 2:searchAccount();break; case 3:setAccountBlockStatus();break;
            case 4:deleteAccount();break; case 5:viewAllTransactions();break; case 6:generateReport();break;
            case 7:printf("ATM cash available: %lld Tk\n",atm.cashBalance);break; case 8:restockATM();break;
            case 9:saveAll();break; case 10:puts("Admin logged out.");break; }
    } while(choice!=10);
}
int main(void) {
    loadData(); printf("Loaded %zu account(s), %zu transaction(s). ATM cash: %lld Tk\n",customerCount,transactionCount,atm.cashBalance);
    int choice;
    do {
        puts("\n========== SMART BANKING SYSTEM ==========");
        puts("1. Create customer account (Add)\n2. ATM customer login\n3. Admin login\n4. Save & Exit");
        choice=readInt("Enter your choice: ",1,4);
        switch(choice){ case 1:createAccount();break; case 2:{ int i=customerLogin(); if(i>=0) customerMenu(i); break; }
            case 3:if(adminLogin()) adminMenu();break; case 4:saveAll();puts("Goodbye.");break; }
    } while(choice!=4);
    return 0;
}
