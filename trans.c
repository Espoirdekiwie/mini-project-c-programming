// Bank-account program reads a random-access file sequentially,
// updates data already written to the file, creates new data to
// be placed in the file, and deletes data previously in the file.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// clientData structure definition
struct clientData {
    unsigned int acctNum; // account number
    char lastName[15];    // account last name
    char firstName[10];   // account first name
    double balance;       // account balance
    char pin[6];          // account PIN (5 digits + null)
};

// prototypes
unsigned int enterChoice(void);
void adminMenu(FILE *fPtr);
void userMenu(FILE *fPtr);
void searchAccount(FILE *fPtr);
void clearInputBuffer(void);
void textFile(FILE *readPtr);
void updateRecord(FILE *fPtr, unsigned int userAccount);
void newRecord(FILE *fPtr);
void deleteRecord(FILE *fPtr);
void viewRecord(FILE *fPtr, unsigned int userAccount);
void viewTransactionHistory(unsigned int account);
void logTransaction(unsigned int account, const char* action, double amount);
void transferFunds(FILE *fPtr, unsigned int senderAccount);
void applyInterest(FILE *fPtr);

void clearInputBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int main(void) {
    setbuf(stdout, NULL);
    FILE *cfPtr; // credit.dat file pointer
    unsigned int choice;

    // fopen opens the file; exits if file cannot be opened
    if ((cfPtr = fopen("credit.dat", "rb+")) == NULL) {
        // create the file if it doesn't exist
        if ((cfPtr = fopen("credit.dat", "wb+")) == NULL) {
            printf("File could not be created.\n");
            exit(-1);
        }
        fclose(cfPtr);
        cfPtr = fopen("credit.dat", "rb+");
    }

    while ((choice = enterChoice()) != 5) {
        switch (choice) {
            case 1:
                adminMenu(cfPtr);
                break;
            case 2:
                newRecord(cfPtr);
                break;
            case 3:
                userMenu(cfPtr);
                break;
            case 4:
                searchAccount(cfPtr);
                break;
            case 5:
                break;
            default:
                puts("Incorrect choice. Please enter a valid number.");
                break;
        }
    }

    fclose(cfPtr);
    return 0; 
} 

unsigned int enterChoice(void) {
    unsigned int menuChoice = 0;
    
    printf("\n==== BANKING SYSTEM ====\n"
           "1 - Administrator Login\n"
           "2 - Create New Account\n"
           "3 - User Login\n"
           "4 - Search Account by Name\n"
           "5 - End Program\n"
           "Enter your choice: ");

    if (scanf("%u", &menuChoice) != 1) {
        clearInputBuffer();
    }
    return menuChoice;
}

void adminMenu(FILE *fPtr) {
    char password[20];
    printf("Enter Administrator Password: ");
    scanf("%19s", password);
    
    if (strcmp(password, "admin123") != 0) {
        printf("Incorrect password!\n");
        return;
    }
    
    unsigned int choice = 0;
    while (choice != 4) {
        printf("\n-- Admin Menu --\n"
               "1 - Generate Accounts Text File\n"
               "2 - Delete an Account\n"
               "3 - Apply Interest to All Accounts\n"
               "4 - Return to Main Menu\n"
               "Choice: ");
        if (scanf("%u", &choice) != 1) {
            clearInputBuffer();
            continue;
        }
        
        if (choice == 1) textFile(fPtr);
        else if (choice == 2) deleteRecord(fPtr);
        else if (choice == 3) applyInterest(fPtr);
    }
}

void userMenu(FILE *fPtr) {
    unsigned int account;
    char pin[6];
    struct clientData client = {0, "", "", 0.0, ""};

    printf("Enter Account Number: ");
    if (scanf("%u", &account) != 1) {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    
    if (account == 0) {
        printf("Invalid input.\n");
        return;
    }

    // Determine if file is large enough
    fseek(fPtr, 0, SEEK_END);
    long int fileSize = ftell(fPtr);
    if (fileSize < (long int)(account * sizeof(struct clientData))) {
        printf("Account does not exist.\n");
        return;
    }

    fseek(fPtr, (account - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum == 0) {
        printf("Account does not exist.\n");
        return;
    }

    printf("Enter PIN: ");
    scanf("%5s", pin);
    if (strcmp(client.pin, pin) != 0) {
        printf("Incorrect PIN.\n");
        return;
    }

    unsigned int choice = 0;
    while (choice != 5) {
        printf("\n-- Welcome %s %s --\n"
               "1 - View Balance\n"
               "2 - Deposit/Withdraw\n"
               "3 - Transfer Funds\n"
               "4 - View Transaction History\n"
               "5 - Logout\n"
               "Choice: ", client.firstName, client.lastName);
        if (scanf("%u", &choice) != 1) {
            clearInputBuffer();
            continue;
        }

        if (choice == 1) viewRecord(fPtr, account);
        else if (choice == 2) updateRecord(fPtr, account);
        else if (choice == 3) transferFunds(fPtr, account);
        else if (choice == 4) viewTransactionHistory(account);
    }
}

void searchAccount(FILE *fPtr) {
    char searchName[15];
    struct clientData client;
    int found = 0;

    printf("Enter First or Last Name to search: ");
    scanf("%14s", searchName);
    
    rewind(fPtr);
    printf("\n%-6s%-16s%-11s\n", "Acct", "Last Name", "First Name");
    printf("----------------------------------------\n");
    
    while (fread(&client, sizeof(struct clientData), 1, fPtr) == 1) {
        if (client.acctNum != 0 && (strcmp(client.lastName, searchName) == 0 || strcmp(client.firstName, searchName) == 0)) {
            printf("%-6d%-16s%-11s\n", client.acctNum, client.lastName, client.firstName);
            found = 1;
        }
    }
    
    if (!found) {
        printf("No accounts found matching '%s'.\n", searchName);
    }
}

void growFileIfNecessary(FILE *fPtr, unsigned int targetAccount) {
    fseek(fPtr, 0, SEEK_END);
    long int fileSize = ftell(fPtr);
    long int targetSize = targetAccount * sizeof(struct clientData);
    
    if (fileSize < targetSize) {
        struct clientData blankClient = {0, "", "", 0.0, ""};
        long int numBlankRecords = (targetSize - fileSize) / sizeof(struct clientData);
        for (long int i = 0; i < numBlankRecords; i++) {
            fwrite(&blankClient, sizeof(struct clientData), 1, fPtr);
        }
    }
}

void newRecord(FILE *fPtr) {
    struct clientData client = {0, "", "", 0.0, ""};
    unsigned int accountNum;

    printf("Enter new account number (e.g. 1, 105, 500): ");
    if (scanf("%u", &accountNum) != 1) {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    if (accountNum == 0) {
        printf("Account number must be greater than 0.\n");
        return;
    }

    growFileIfNecessary(fPtr, accountNum);

    fseek(fPtr, (accountNum - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum != 0) {
        printf("Account #%d already contains information.\n", client.acctNum);
    } else {
        printf("Enter lastname, firstname, initial balance:\n? ");
        scanf("%14s%9s%lf", client.lastName, client.firstName, &client.balance);
        
        printf("Set a 5-digit PIN for the account: ");
        scanf("%5s", client.pin);

        client.acctNum = accountNum;
        
        fseek(fPtr, -(long int)sizeof(struct clientData), SEEK_CUR);
        fwrite(&client, sizeof(struct clientData), 1, fPtr);
        
        logTransaction(accountNum, "Account Created", client.balance);
        printf("Account #%d successfully created.\n", accountNum);
    }
}

void textFile(FILE *readPtr) {
    FILE *writePtr;
    struct clientData client = {0, "", "", 0.0, ""};

    if ((writePtr = fopen("accounts.txt", "w")) == NULL) {
        puts("File could not be opened.");
    } else {
        rewind(readPtr);
        fprintf(writePtr, "%-6s%-16s%-11s%10s\n", "Acct", "Last Name", "First Name", "Balance");

        while (fread(&client, sizeof(struct clientData), 1, readPtr) == 1) {
            if (client.acctNum != 0) {
                fprintf(writePtr, "%-6d%-16s%-11s%10.2f\n", client.acctNum, client.lastName, client.firstName, client.balance);
            }
        }
        fclose(writePtr);
        printf("Saved to accounts.txt successfully.\n");
    }
}

void viewRecord(FILE *fPtr, unsigned int userAccount) {
    struct clientData client = {0, "", "", 0.0, ""};
    fseek(fPtr, (userAccount - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);
    
    printf("\n%-6s%-16s%-11s%10s\n", "Acct", "Last Name", "First Name", "Balance");
    printf("%-6d%-16s%-11s%10.2f\n", client.acctNum, client.lastName, client.firstName, client.balance);
}

void updateRecord(FILE *fPtr, unsigned int userAccount) {
    double transaction;
    struct clientData client = {0, "", "", 0.0, ""};

    fseek(fPtr, (userAccount - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    printf("%-6d%-16s%-11s%10.2f\n\n", client.acctNum, client.lastName, client.firstName, client.balance);
    printf("Enter charge (-) or payment (+): ");
    
    if (scanf("%lf", &transaction) != 1) {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    
    client.balance += transaction;
    // ensure clear format using %10.2f
    printf("New Balance:\n%-6d%-16s%-11s%10.2f\n", client.acctNum, client.lastName, client.firstName, client.balance);

    fseek(fPtr, -(long int)sizeof(struct clientData), SEEK_CUR);
    fwrite(&client, sizeof(struct clientData), 1, fPtr);
    
    if (transaction > 0) logTransaction(userAccount, "Deposit", transaction);
    else if (transaction < 0) logTransaction(userAccount, "Withdrawal", (transaction * -1));
}

void deleteRecord(FILE *fPtr) {
    struct clientData client;
    struct clientData blankClient = {0, "", "", 0.0, ""};
    unsigned int accountNum;

    printf("Enter account number to delete: ");
    if (scanf("%u", &accountNum) != 1) {
        clearInputBuffer();
        printf("Invalid account number.\n");
        return;
    }
    if(accountNum == 0) return;

    fseek(fPtr, 0, SEEK_END);
    if (ftell(fPtr) < (long int)(accountNum * sizeof(struct clientData))) {
        printf("Account %d does not exist.\n", accountNum);
        return;
    }

    fseek(fPtr, (accountNum - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&client, sizeof(struct clientData), 1, fPtr);

    if (client.acctNum == 0) {
        printf("Account %d does not exist.\n", accountNum);
    } else {
        fseek(fPtr, -(long int)sizeof(struct clientData), SEEK_CUR);
        fwrite(&blankClient, sizeof(struct clientData), 1, fPtr);
        printf("Account %d deleted.\n", accountNum);
        logTransaction(accountNum, "Account Deleted", 0);
    }
}

void logTransaction(unsigned int account, const char* action, double amount) {
    FILE *logFile = fopen("transactions.log", "a");
    if (logFile != NULL) {
        time_t t = time(NULL);
        struct tm *tm_info = localtime(&t);
        char timeStr[26];
        strftime(timeStr, 26, "%Y-%m-%d %H:%M:%S", tm_info);
        
        fprintf(logFile, "[%s] Account %d | Action: %-15s | Amount: %.2f\n", timeStr, account, action, amount);
        fclose(logFile);
    }
}

void viewTransactionHistory(unsigned int account) {
    FILE *logFile = fopen("transactions.log", "r");
    if (logFile == NULL) {
        printf("No transaction history found.\n");
        return;
    }

    char line[256];
    char searchStr[32];
    sprintf(searchStr, "Account %d |", account);
    int found = 0;
    
    printf("\n-- Transaction History --\n");
    while (fgets(line, sizeof(line), logFile)) {
        if (strstr(line, searchStr) != NULL) {
            printf("%s", line);
            found = 1;
        }
    }
    if (!found) {
        printf("No transactions for this account.\n");
    }
    fclose(logFile);
}

void transferFunds(FILE *fPtr, unsigned int senderAccount) {
    unsigned int receiverAccount;
    double amount;
    struct clientData sender = {0, "", "", 0.0, ""};
    struct clientData receiver = {0, "", "", 0.0, ""};

    printf("Enter destination account number: ");
    if (scanf("%u", &receiverAccount) != 1) {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }

    if (receiverAccount == 0 || receiverAccount == senderAccount) {
        printf("Invalid destination account.\n");
        return;
    }

    fseek(fPtr, 0, SEEK_END);
    long int fileSize = ftell(fPtr);
    if (fileSize < (long int)(receiverAccount * sizeof(struct clientData))) {
        printf("Destination account does not exist.\n");
        return;
    }

    fseek(fPtr, (receiverAccount - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&receiver, sizeof(struct clientData), 1, fPtr);

    if (receiver.acctNum == 0) {
        printf("Destination account does not exist.\n");
        return;
    }

    printf("Enter amount to transfer: ");
    if (scanf("%lf", &amount) != 1) {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }

    if (amount <= 0) {
        printf("Amount must be greater than 0.\n");
        return;
    }

    fseek(fPtr, (senderAccount - 1) * sizeof(struct clientData), SEEK_SET);
    fread(&sender, sizeof(struct clientData), 1, fPtr);

    if (sender.balance < amount) {
        printf("Insufficient funds.\n");
        return;
    }

    sender.balance -= amount;
    receiver.balance += amount;

    fseek(fPtr, (senderAccount - 1) * sizeof(struct clientData), SEEK_SET);
    fwrite(&sender, sizeof(struct clientData), 1, fPtr);

    fseek(fPtr, (receiverAccount - 1) * sizeof(struct clientData), SEEK_SET);
    fwrite(&receiver, sizeof(struct clientData), 1, fPtr);

    logTransaction(senderAccount, "Transfer Out", amount);
    logTransaction(receiverAccount, "Transfer In", amount);

    printf("Successfully transferred %.2f to Account %d.\n", amount, receiverAccount);
}

void applyInterest(FILE *fPtr) {
    double rate;
    printf("Enter interest rate percentage (e.g., 5 for 5%%): ");
    if (scanf("%lf", &rate) != 1) {
        clearInputBuffer();
        printf("Invalid input.\n");
        return;
    }
    
    if (rate <= 0) {
        printf("Rate must be positive.\n");
        return;
    }
    
    double multiplier = rate / 100.0;
    struct clientData client = {0, "", "", 0.0, ""};
    
    rewind(fPtr);
    int count = 0;
    while (fread(&client, sizeof(struct clientData), 1, fPtr) == 1) {
        if (client.acctNum != 0 && client.balance > 0) {
            double interest = client.balance * multiplier;
            client.balance += interest;
            
            fseek(fPtr, -(long int)sizeof(struct clientData), SEEK_CUR);
            fwrite(&client, sizeof(struct clientData), 1, fPtr);
            fflush(fPtr);
            
            logTransaction(client.acctNum, "Interest Appl.", interest);
            count++;
        }
    }
    printf("Interest applied to %d accounts.\n", count);
}