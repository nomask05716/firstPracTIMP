#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <ctime>
using namespace std;


struct Client {
    int id;
    string fullName;
    string login;
    string password;
    string role;      
    bool isBlocked;
    int failedLogins;
};

struct BankAccount {
    string accountNumber;
    double balance;
    string currency;
    int ownerID;
};

struct Transaction {
    int id;
    double amount;
    string date;
    string sender;
    string receiver;
    string status;     
};

class DataAccess {
public:
    map<int, Client> clients;
    map<string, BankAccount> accounts;
    vector<Transaction> transactions;
    vector<pair<string, string>> accessLog;
    vector<pair<string, string>> securityEvents;
    int nextTransactionID = 1;
    DataAccess() {
        clients[101] = { 101, "Васильев Дмитрий Николаевич", "vasilek", "pass123", "client", false, 0 }; 
        clients[102] = { 102, "Морозов Сергей Владимирович", "moroz", "qwerty", "operator", false, 0 };
        clients[103] = { 103, "Мальцев Олег Петрович", "malek", "secure1", "security", false, 0 };
        accounts["RU001"] = { "RU001", 150000.00, "RU", 101 };
        accounts["RU002"] = { "RUZ002", 320000.00, "RU", 102 };
        accounts["RU003"] = { "KZ003", 75000.50,  "EU", 101 };
    }
    Client* findClient(const string& login) {
        for (auto& [id, c] : clients)
            if (c.login == login) {
                return &c;
            }
        return nullptr;
    }
    void blockClient(int id) {
        if (clients.count(id)){
            clients[id].isBlocked = true;
        }
    }
    void incrementFailedLogins(const string& login) {
        Client* c = findClient(login);
        if (c){
            c->failedLogins++;
        }
    }
    void resetFailedLogins(const string& login) {
        Client* c = findClient(login);
        if (c) c->failedLogins = 0;
    }

    BankAccount* getAccount(const string& number) {
        if (accounts.count(number)){
            return &accounts[number];
        }
        return nullptr;
    }
    void deposit(const string& number, double amount) {
        if (accounts.count(number)) {
            accounts[number].balance += amount;
        }
    }
    bool withdraw(const string& number, double amount) {
        if (accounts.count(number) && accounts[number].balance >= amount) {
            accounts[number].balance -= amount;
            return true;
        }
        return false;
    }

    void addTransaction(double amount, const string& sender,const string& receiver, const string& status) {
        time_t now = time(0);
        char buf[20];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
        transactions.push_back({ nextTransactionID++, amount, buf, sender, receiver, status });
    }
    void addAccessLog(const string& user, const string& event) {
        accessLog.push_back({ user, event });
    }
    void addSecurityEvent(const string& type, const string& desc) {
        securityEvents.push_back({ type, desc });
    }
};

class BusinessLogic {
public:
    int authorizeUser(DataAccess& db, const string& login, const string& password) {
        Client* c = db.findClient(login);
        if (!c) {
            cout << "[ОШИБКА] Пользователь не найден." << endl;
            db.addSecurityEvent("НЕУДАЧНАЯ_ПОПЫТКА_ВХОДА", "Логин не существует: " + login);
            return -1;
        }
        if (c->isBlocked) {
            cout << "[ЗАБЛОКИРОВАН] Аккаунт заблокирован. Обратитесь в поддержку." << endl;
            db.addSecurityEvent("ПОПЫТКА_ВХОДА_БЛОК", "Логин: " + login);
            return -1;
        }
        if (c->password != password) {
            db.incrementFailedLogins(login);
            cout << "[ОШИБКА] Неверный пароль. Попыток: " << c->failedLogins + 1 << endl;
            if (c->failedLogins + 1 >= 3) {
                db.blockClient(c->id);
                cout << "[БЕЗОПАСНОСТЬ] Аккаунт заблокирован после 3 неудачных попыток!" << endl;
                db.addSecurityEvent("АВТОБЛОКИРОВКА", "Логин: " + login);
            }
            return -1;
        }
        db.resetFailedLogins(login);
        db.addAccessLog(login, "ВХОД ВЫПОЛНЕН");
        cout << "[ВХОД] Добро пожаловать, " << c->fullName << "! Роль: " << c->role << endl;
        return c->id;
    }
    void logout(DataAccess& db, const string& login) {
        db.addAccessLog(login, "ВЫХОД ИЗ СИСТЕМЫ");
        cout << "[ВЫХОД] Сессия завершена." << endl;
    }
    void showBalance(DataAccess& db, const string& accountNumber) {
        BankAccount* acc = db.getAccount(accountNumber);
        if (!acc) { 
            cout << "[ОШИБКА] Счет не найден." << endl; 
            return; 
        }
        cout << "[СЧЕТ] " << acc->accountNumber<< " | Баланс: " << acc->balance << " " << acc->currency << endl;
    }
    void depositToAccount(DataAccess& db, const string& accountNumber, double amount) {
        if (amount <= 0) { 
            cout << "[ОШИБКА] Сумма должна быть положительной." << endl; 
            return; 
        }
        BankAccount* acc = db.getAccount(accountNumber);
        if (!acc) { 
            cout << "[ОШИБКА] Счет не найден." << endl; 
            return; 
        }
        db.deposit(accountNumber, amount);
        db.addTransaction(amount, "КАССА", accountNumber, "OK");
        cout << "[ПОПОЛНЕНИЕ] Счет " << accountNumber << " пополнен на " << amount << " KZT." << endl;
    }
    bool transferFunds(DataAccess& db, const string& from, const string& to, double amount) {
        if (amount <= 0) { 
            cout << "[ОШИБКА] Некорректная сумма." << endl; 
            return false; 
        }
        BankAccount* src = db.getAccount(from);
        BankAccount* dst = db.getAccount(to);
        if (!src || !dst) { 
            cout << "[ОШИБКА] Один из счетов не найден." << endl; 
            return false; 
        }
        if (amount > 1000000.0) {
            cout << "[ЛИМИТ] Превышен лимит одной транзакции." << endl;
            db.addTransaction(amount, from, to, "ЗАБЛОКИРОВАНА");
            db.addSecurityEvent("ПРЕВЫШЕНИЕ_ЛИМИТА", from + " -> " + to + " : " + to_string(amount));
            return false;
        }
        string status = analyzeSuspicion(db, from, amount);
        if (!db.withdraw(from, amount)) {
            cout << "[ОШИБКА] Недостаточно средств на счете " << from << "." << endl;
            db.addTransaction(amount, from, to, "ЗАБЛОКИРОВАНА");
            return false;
        }
        db.deposit(to, amount);
        db.addTransaction(amount, from, to, status);
        cout << "[ПЕРЕВОД] " << from << " -> " << to << " : " << amount << " KZT. Статус: " << status << endl;
        return true;
    }
    string analyzeSuspicion(DataAccess& db, const string& accountNumber, double amount) {
        if (amount > 500000.0) {
            cout << "[ПОДОЗРЕНИЕ] Крупная транзакция с " << accountNumber << "!" << endl;
            db.addSecurityEvent("КРУПНАЯ_ТРАНЗАКЦИЯ", accountNumber + " : " + to_string(amount));
            return "ПОДОЗРИТЕЛЬНАЯ";
        }
        int recent = 0;
        for (auto& t : db.transactions)
            if (t.sender == accountNumber){
                recent++;
            }
        if (recent >= 5) {
            cout << "[ПОДОЗРЕНИЕ] Частые переводы с " << accountNumber << "!" << endl;
            db.addSecurityEvent("ЧАСТЫЕ_ПЕРЕВОДЫ", accountNumber);
            return "ПОДОЗРИТЕЛЬНАЯ";
        }
        return "OK";
    }
    bool checkRole(DataAccess& db, int clientID, const string& requiredRole) {
        if (!db.clients.count(clientID)) {
            return false;
        }
        const string& role = db.clients[clientID].role;
        if (role == requiredRole || role == "security") {
            db.addAccessLog(to_string(clientID), "ДОСТУП РАЗРЕШЕН: " + requiredRole);
            return true;
        }
        cout << "[ДОСТУП ЗАПРЕЩЕН] Недостаточно прав для операции: " << requiredRole << endl;
        db.addAccessLog(to_string(clientID), "ДОСТУП ЗАПРЕЩЕН: " + requiredRole);
        db.addSecurityEvent("НАРУШЕНИЕ_ДОСТУПА", "ID:" + to_string(clientID) + " требует " + requiredRole);
        return false;
    }
    void blockAccount(DataAccess& db, int operatorID, int targetClientID) {
        if (!checkRole(db, operatorID, "operator")){
            return;
        }
        db.blockClient(targetClientID);
        cout << "[БЛОКИРОВКА] Клиент ID " << targetClientID << " заблокирован оператором " << operatorID << "." << endl;
        db.addSecurityEvent("БЛОКИРОВКА_АККАУНТА", "Клиент ID: " + to_string(targetClientID));
    }
};

class Presentation {
public:
    void showMainMenu() {
        cout << "     СИСТЕМА БАНКОВСКОЙ БЕЗОПАСНОСТИ    " << endl;
        cout << "           1. Авторизация                       " << endl;
        cout << "           2. Просмотр баланса счета            " << endl;
        cout << "           3. Пополнение счета                  " << endl;
        cout << "           4. Перевод средств                   " << endl;
        cout << "           5. История транзакций                " << endl;
        cout << "           6. Журнал доступа                    " << endl;
        cout << "           7. События безопасности              " << endl;
        cout << "           8. Заблокировать клиента (оператор)  " << endl;
        cout << "           9. Выход                             " << endl;
        cout << "Выберите: ";
    }
    void showTransactions(DataAccess& db) {
        cout << "\n=== ИСТОРИЯ ТРАНЗАКЦИЙ ===" << endl;
        if (db.transactions.empty()) { 
            cout << "Транзакций нет." << endl; 
            return; 
        }
        for (auto& t : db.transactions)
            cout << "[" << t.id << "] " << t.date << " | "<< t.sender << " -> " << t.receiver<< " | " << t.amount << " Статус: " << t.status << endl;
    }
    void showAccessLog(DataAccess& db) {
        cout << "\n=== ЖУРНАЛ ДОСТУПА ===" << endl;
        if (db.accessLog.empty()) { cout << "Событий нет." << endl; return; }
        for (auto& e : db.accessLog)
            cout << "Пользователь [" << e.first << "] -> " << e.second << endl;
    }
    void showSecurityEvents(DataAccess& db) {
        cout << "\n=== СОБЫТИЯ БЕЗОПАСНОСТИ ===" << endl;
        if (db.securityEvents.empty()) { cout << "Событий нет." << endl; return; }
        for (auto& e : db.securityEvents)
            cout << "[" << e.first << "] " << e.second << endl;
    }
    void showAllAccounts(DataAccess& db, int clientID) {
        cout << "\n=== СЧЕТА КЛИЕНТА ===" << endl;
        bool found = false;
        for (auto& [num, acc] : db.accounts)
            if (acc.ownerID == clientID) {
                cout << "  Счет: " << acc.accountNumber<< " | Баланс: " << acc.balance<< " " << acc.currency << endl;
                found = true;
            }
        if (!found) cout << "Счетов не найдено." << endl;
    }
};

int main() {
    DataAccess db;
    BusinessLogic logic;
    Presentation ui;
    int choice;
    int currentUserID = -1;
    string currentLogin;
    bool running = true;
    cout << "Тестовые пользователи: vasilek/pass123,moroz/qwerty,malek/secure1" << endl;
    while (running) {
        ui.showMainMenu();
        cin >> choice;
        switch (choice) {

        // Авторизация
        case 1: {
            string login, password;
            cout << "Логин: "; cin >> login;
            cout << "Пароль: "; cin >> password;
            currentUserID = logic.authorizeUser(db, login, password);
            if (currentUserID != -1) currentLogin = login;
            break;
        }

        //Баланс 
        case 2: {
            if (currentUserID == -1) { cout << "[ОШИБКА] Сначала войдите в систему." << endl; break; }
            ui.showAllAccounts(db, currentUserID);
            cout << "Введите номер счета: ";
            string acc; cin >> acc;
            logic.showBalance(db, acc);
            break;
        }

        //Пополнение
        case 3: {
            if (currentUserID == -1) { cout << "[ОШИБКА] Сначала войдите в систему." << endl; break; }
            string acc; double amount;
            cout << "Номер счета: "; cin >> acc;
            cout << "Сумма: "; cin >> amount;
            logic.depositToAccount(db, acc, amount);
            break;
        }

        //Перевод
        case 4: {
            if (currentUserID == -1) { cout << "[ОШИБКА] Сначала войдите в систему." << endl; break; }
            string from, to; double amount;
            cout << "Счет списания: "; cin >> from;
            cout << "Счет получателя: "; cin >> to;
            cout << "Сумма: "; cin >> amount;
            logic.transferFunds(db, from, to, amount);
            break;
        }

        //История транзакций
        case 5:
            ui.showTransactions(db);
            break;

        //Журнал доступа
        case 6:
            ui.showAccessLog(db);
            break;

        //События безопасности
        case 7:
            ui.showSecurityEvents(db);
            break;

        //Блокировка клиента
        case 8: {
            if (currentUserID == -1) { cout << "[ОШИБКА] Сначала войдите в систему." << endl; break; }
            int targetID;
            cout << "ID клиента для блокировки: "; cin >> targetID;
            logic.blockAccount(db, currentUserID, targetID);
            break;
        }

        //9. Выход
        case 9:
            if (currentUserID != -1) logic.logout(db, currentLogin);
            running = false;
            break;
        default:
            cout << "[ОШИБКА] Неверный выбор." << endl;
        }
    }
    return 0;
}