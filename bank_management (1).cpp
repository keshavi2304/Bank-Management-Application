/*
 * ============================================================
 *   Bank Management Application
 *   Language  : C++
 *   Concepts  : OOP (Inheritance, Encapsulation, Polymorphism)
 *               File Handling for persistent storage
 *   Features  : Create Account, Deposit, Withdraw,
 *               Balance Inquiry, View All Accounts,
 *               Delete Account
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>
#include <vector>
#include <ctime>
#include <limits>

using namespace std;

// ─────────────────────────────────────────────
//  Utility helpers
// ─────────────────────────────────────────────
string currentTimestamp() {
    time_t now = time(nullptr);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(buf);
}

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void printLine(char c = '-', int n = 55) {
    cout << string(n, c) << "\n";
}

// ─────────────────────────────────────────────
//  Base class: Person
// ─────────────────────────────────────────────
class Person {
protected:
    string name;
    string phone;
    string address;

public:
    Person() {}
    Person(const string& n, const string& ph, const string& addr)
        : name(n), phone(ph), address(addr) {}

    string getName()    const { return name; }
    string getPhone()   const { return phone; }
    string getAddress() const { return address; }

    void setName(const string& n)    { name = n; }
    void setPhone(const string& p)   { phone = p; }
    void setAddress(const string& a) { address = a; }

    virtual void display() const {
        cout << "  Name    : " << name    << "\n"
             << "  Phone   : " << phone   << "\n"
             << "  Address : " << address << "\n";
    }

    virtual ~Person() {}
};

// ─────────────────────────────────────────────
//  Derived class: BankAccount
// ─────────────────────────────────────────────
class BankAccount : public Person {
private:
    long long accountNumber;
    string    accountType;   // "Savings" | "Current"
    double    balance;
    string    createdAt;

public:
    // ── Constructors ──────────────────────────
    BankAccount()
        : accountNumber(0), accountType("Savings"), balance(0.0) {}

    BankAccount(long long accNo, const string& n, const string& ph,
                const string& addr, const string& type, double bal)
        : Person(n, ph, addr),
          accountNumber(accNo), accountType(type),
          balance(bal), createdAt(currentTimestamp()) {}

    // ── Getters ───────────────────────────────
    long long   getAccountNumber() const { return accountNumber; }
    string      getAccountType()   const { return accountType;   }
    double      getBalance()       const { return balance;       }
    string      getCreatedAt()     const { return createdAt;     }

    // ── Core Operations ───────────────────────
    bool deposit(double amount) {
        if (amount <= 0) return false;
        balance += amount;
        return true;
    }

    bool withdraw(double amount) {
        if (amount <= 0 || amount > balance) return false;
        balance -= amount;
        return true;
    }

    // ── Display ───────────────────────────────
    void display() const override {
        printLine();
        cout << fixed << setprecision(2);
        cout << "  Account No : " << accountNumber  << "\n"
             << "  Type       : " << accountType    << "\n"
             << "  Balance    : Rs. " << balance    << "\n"
             << "  Opened     : " << createdAt      << "\n";
        Person::display();
        printLine();
    }

    // ── File serialisation (CSV) ──────────────
    // Format: accNo|name|phone|address|type|balance|createdAt
    string serialize() const {
        ostringstream oss;
        oss << accountNumber << "|" << name     << "|" << phone   << "|"
            << address       << "|" << accountType << "|"
            << fixed << setprecision(2) << balance << "|" << createdAt;
        return oss.str();
    }

    static BankAccount deserialize(const string& line) {
        BankAccount acc;
        istringstream iss(line);
        string token;
        vector<string> fields;
        while (getline(iss, token, '|')) fields.push_back(token);
        if (fields.size() >= 7) {
            acc.accountNumber = stoll(fields[0]);
            acc.name          = fields[1];
            acc.phone         = fields[2];
            acc.address       = fields[3];
            acc.accountType   = fields[4];
            acc.balance       = stod(fields[5]);
            acc.createdAt     = fields[6];
        }
        return acc;
    }
};

// ─────────────────────────────────────────────
//  Bank class – manages all accounts + file I/O
// ─────────────────────────────────────────────
class Bank {
private:
    const string DATA_FILE = "accounts.dat";
    vector<BankAccount> accounts;

    // ── File helpers ──────────────────────────
    void loadFromFile() {
        accounts.clear();
        ifstream fin(DATA_FILE);
        if (!fin.is_open()) return;
        string line;
        while (getline(fin, line)) {
            if (!line.empty())
                accounts.push_back(BankAccount::deserialize(line));
        }
        fin.close();
    }

    void saveToFile() const {
        ofstream fout(DATA_FILE, ios::trunc);
        for (const auto& acc : accounts)
            fout << acc.serialize() << "\n";
        fout.close();
    }

    // ── Find account index (returns -1 if not found) ──
    int findIndex(long long accNo) const {
        for (int i = 0; i < (int)accounts.size(); i++)
            if (accounts[i].getAccountNumber() == accNo) return i;
        return -1;
    }

    // ── Generate unique account number ────────
    long long generateAccountNumber() const {
        long long base = 100000000LL; // 9-digit starting point
        if (accounts.empty()) return base;
        long long maxNo = 0;
        for (const auto& a : accounts)
            if (a.getAccountNumber() > maxNo)
                maxNo = a.getAccountNumber();
        return maxNo + 1;
    }

public:
    Bank() { loadFromFile(); }

    // ── 1. Create Account ─────────────────────
    void createAccount() {
        printLine('=');
        cout << "        CREATE NEW BANK ACCOUNT\n";
        printLine('=');

        string name, phone, address, type;
        double initialDeposit;

        clearInput();
        cout << "  Full Name    : "; getline(cin, name);
        cout << "  Phone Number : "; getline(cin, phone);
        cout << "  Address      : "; getline(cin, address);

        cout << "  Account Type (1-Savings / 2-Current) : ";
        int choice; cin >> choice;
        type = (choice == 2) ? "Current" : "Savings";

        cout << "  Initial Deposit (Rs.) : ";
        cin >> initialDeposit;
        if (initialDeposit < 0) initialDeposit = 0;

        long long accNo = generateAccountNumber();
        BankAccount newAcc(accNo, name, phone, address, type, initialDeposit);
        accounts.push_back(newAcc);
        saveToFile();

        cout << "\n  ✔  Account created successfully!\n";
        cout << "  Your Account Number : " << accNo << "\n";
        printLine('=');
    }

    // ── 2. Deposit ────────────────────────────
    void deposit() {
        printLine('=');
        cout << "              DEPOSIT\n";
        printLine('=');

        long long accNo; double amount;
        cout << "  Account Number : "; cin >> accNo;
        int idx = findIndex(accNo);
        if (idx == -1) { cout << "  ✘  Account not found.\n"; return; }

        cout << "  Amount to Deposit (Rs.) : "; cin >> amount;
        if (accounts[idx].deposit(amount)) {
            saveToFile();
            cout << fixed << setprecision(2);
            cout << "  ✔  Rs. " << amount << " deposited.\n"
                 << "  New Balance : Rs. " << accounts[idx].getBalance() << "\n";
        } else {
            cout << "  ✘  Invalid amount.\n";
        }
        printLine('=');
    }

    // ── 3. Withdraw ───────────────────────────
    void withdraw() {
        printLine('=');
        cout << "              WITHDRAWAL\n";
        printLine('=');

        long long accNo; double amount;
        cout << "  Account Number : "; cin >> accNo;
        int idx = findIndex(accNo);
        if (idx == -1) { cout << "  ✘  Account not found.\n"; return; }

        cout << fixed << setprecision(2);
        cout << "  Current Balance : Rs. " << accounts[idx].getBalance() << "\n";
        cout << "  Amount to Withdraw (Rs.) : "; cin >> amount;

        if (accounts[idx].withdraw(amount)) {
            saveToFile();
            cout << "  ✔  Rs. " << amount << " withdrawn.\n"
                 << "  Remaining Balance : Rs. " << accounts[idx].getBalance() << "\n";
        } else {
            cout << "  ✘  Insufficient balance or invalid amount.\n";
        }
        printLine('=');
    }

    // ── 4. Balance Inquiry ────────────────────
    void checkBalance() const {
        printLine('=');
        cout << "           BALANCE INQUIRY\n";
        printLine('=');

        long long accNo;
        cout << "  Account Number : "; cin >> accNo;
        int idx = findIndex(accNo);
        if (idx == -1) { cout << "  ✘  Account not found.\n"; return; }

        accounts[idx].display();
    }

    // ── 5. View All Accounts ──────────────────
    void viewAllAccounts() const {
        printLine('=');
        cout << "           ALL ACCOUNTS\n";
        printLine('=');
        if (accounts.empty()) {
            cout << "  No accounts found.\n";
            printLine('=');
            return;
        }
        cout << fixed << setprecision(2);
        cout << left
             << setw(14) << "Acc No"
             << setw(20) << "Name"
             << setw(12) << "Type"
             << "Balance (Rs.)\n";
        printLine();
        for (const auto& acc : accounts) {
            cout << setw(14) << acc.getAccountNumber()
                 << setw(20) << acc.getName()
                 << setw(12) << acc.getAccountType()
                 << acc.getBalance() << "\n";
        }
        printLine('=');
        cout << "  Total Accounts : " << accounts.size() << "\n";
        printLine('=');
    }

    // ── 6. Delete Account ─────────────────────
    void deleteAccount() {
        printLine('=');
        cout << "           DELETE ACCOUNT\n";
        printLine('=');

        long long accNo;
        cout << "  Account Number : "; cin >> accNo;
        int idx = findIndex(accNo);
        if (idx == -1) { cout << "  ✘  Account not found.\n"; return; }

        accounts[idx].display();
        cout << "  Confirm delete? (y/n) : ";
        char confirm; cin >> confirm;
        if (confirm == 'y' || confirm == 'Y') {
            accounts.erase(accounts.begin() + idx);
            saveToFile();
            cout << "  ✔  Account deleted successfully.\n";
        } else {
            cout << "  Operation cancelled.\n";
        }
        printLine('=');
    }
};

// ─────────────────────────────────────────────
//  Main Menu
// ─────────────────────────────────────────────
void printMenu() {
    printLine('=');
    cout << "     THIRANEX – BANK MANAGEMENT SYSTEM\n";
    printLine('=');
    cout << "  1. Create Account\n"
         << "  2. Deposit\n"
         << "  3. Withdraw\n"
         << "  4. Balance Inquiry\n"
         << "  5. View All Accounts\n"
         << "  6. Delete Account\n"
         << "  0. Exit\n";
    printLine('=');
    cout << "  Enter choice : ";
}

int main() {
    Bank bank;
    int choice;

    do {
        printMenu();
        cin >> choice;

        switch (choice) {
            case 1: bank.createAccount();    break;
            case 2: bank.deposit();          break;
            case 3: bank.withdraw();         break;
            case 4: bank.checkBalance();     break;
            case 5: bank.viewAllAccounts();  break;
            case 6: bank.deleteAccount();    break;
            case 0:
                cout << "\n  Thank you for using Thiranex Bank. Goodbye!\n\n";
                break;
            default:
                cout << "  ✘  Invalid choice. Try again.\n";
        }

    } while (choice != 0);

    return 0;
}
