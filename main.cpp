#include <iostream>
#include <limits>
#include <string>
#include <cctype>
#include <cstdio>
using namespace std;

//константи кольорів
const char* CLR_RESET  = "\033[0m";   // скидання на стандартний білий
const char* CLR_GRAY   = "\033[90m";  // темно-сірий
const char* CLR_RED    = "\033[91m";  // червоний 
const char* CLR_GREEN  = "\033[92m";  // зелений
const char* CLR_YELLOW = "\033[93m";  // золотий 
const char* CLR_CYAN   = "\033[96m";  // бірюзовий 
void printError(const char* message) {
    printf("\n  %s[ ! ] %s%s\n\n", CLR_RED, message, CLR_RESET);
}

// правила бібліотеки та обмеження вводу (щоб не ламалися таблиці)
const int LOAN_DAYS = 14;
const int FINE_PER_DAY = 2;
const int MAX_BOOKS_PER_READER = 3;
const int MAX_ID = 9999;
const int MIN_YEAR = 1450;
const int MAX_YEAR = 2026;
const int MAX_COPIES = 999;
const int MAX_DAY = 100000;
const size_t MAX_TITLE_LEN = 22;
const size_t MAX_AUTHOR_LEN = 16;
const size_t MAX_NAME_LEN = 18;
const size_t MAX_PREVIEW_LEN = 200;

enum class OperationType {
    ISSUE,
    RETURN
};

ostream& operator<<(ostream& os, OperationType type) {
    if (type == OperationType::ISSUE) {
        os << "ВИДАЧА";
    } else {
        os << "ПОВЕРНЕННЯ";
    }
    return os;
}

struct Book {
    int id;
    string title;
    string author;
    int year;
    int totalCopies;
    int availableCopies;
    int borrowCount;
    string preview;
};

ostream& operator<<(ostream& os, const Book& book) {
    char copies[64];
    snprintf(copies, sizeof(copies), "%d/%d", book.availableCopies, book.totalCopies);


    char line[256];
    snprintf(line, sizeof(line), "  | #%-4d | %-22.22s | %-16.16s | %-4d | %-7s | %-5d |",
             book.id,
             book.title.c_str(),
             book.author.c_str(),
             book.year,
             copies,
             book.borrowCount);

    os << line;
    return os;
}

string toLower(string str) {
    for (size_t i = 0; i < str.length(); i++) {
        unsigned char c = (unsigned char)str[i];
        str[i] = (char)tolower(c);
    }
    return str;
}



struct BookArray {
    Book* data;
    int size;
    int capacity;
};

void initBookArray(BookArray& arr) {
    arr.capacity = 4;
    arr.size = 0;
    arr.data = new Book[arr.capacity];
}

void freeBookArray(BookArray& arr) {
    delete[] arr.data;
    arr.data = nullptr;
    arr.size = 0;
    arr.capacity = 0;
}

void pushBook(BookArray& arr, const Book& book) {
    if (arr.size == arr.capacity) {
        int newCapacity = arr.capacity * 2;
        Book* newData = new Book[newCapacity];

        for (int i = 0; i < arr.size; i++) {
            newData[i] = arr.data[i];
        }

        delete[] arr.data;
        arr.data = newData;
        arr.capacity = newCapacity;
    }

    arr.data[arr.size] = book;
    arr.size++;
}

void removeBookAt(BookArray& arr, int index) {
    arr.size--;
    for (int i = index; i < arr.size; i++) {
        arr.data[i] = arr.data[i + 1];
    }
}

int findBookIndexById(const BookArray& arr, int id) {
    for (int i = 0; i < arr.size; i++) {
        if (arr.data[i].id == id) {
            return i;
        }
    }
    return -1;
}

int findDuplicateBook(const BookArray& arr, const string& title, const string& author) {
    string lowTitle = toLower(title);
    string lowAuthor = toLower(author);
    for (int i = 0; i < arr.size; i++) {
        if (toLower(arr.data[i].title) == lowTitle && toLower(arr.data[i].author) == lowAuthor) {
            return i;
        }
    }
    return -1;
}



// однозв'язний список позичок
struct LoanNode {
    int bookId;
    string readerName;
    int issueDay;
    LoanNode* next;
};

void addLoan(LoanNode*& head, int bookId, const string& readerName, int issueDay) {
    LoanNode* newNode = new LoanNode;
    newNode->bookId = bookId;
    newNode->readerName = readerName;
    newNode->issueDay = issueDay;
    newNode->next = head;

    head = newNode;
}

//без урахування регістру
int countReaderLoans(const LoanNode* head, const string& readerName) {
    int count = 0;
    const LoanNode* current = head;

    while (current != nullptr) {
        if (toLower(current->readerName) == toLower(readerName)) {
            count++;
        }
        current = current->next;
    }

    return count;
}

void freeLoans(LoanNode*& head) {
    while (head != nullptr) {
        LoanNode* toDelete = head;
        head = head->next;
        delete toDelete;
    }
}

LoanNode* findLoan(LoanNode* head, int bookId, const string& reader) {
    for (LoanNode* cur = head; cur != nullptr; cur = cur->next) {
        if (cur->bookId == bookId && toLower(cur->readerName) == toLower(reader)) {
            return cur;
        }
    }
    return nullptr;
}

bool removeLoan(LoanNode*& head, int bookId, const string& reader, int issueDay) {
    LoanNode* prev = nullptr;
    LoanNode* cur = head;
    while (cur != nullptr) {
        if (cur->bookId == bookId && cur->issueDay == issueDay && toLower(cur->readerName) == toLower(reader)) {
            if (prev != nullptr) {
                prev->next = cur->next;
            } else {
                head = cur->next;
            }
            delete cur;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}



string normalizeSpaces(const string& s) {
    string result;
    bool prevSpace = true;

    for (size_t i = 0; i < s.length(); i++) {
        char ch = s[i];
        if (ch == ' ' || ch == '\t' || ch == '\r') {
            if (!prevSpace) {
                result += ' ';
                prevSpace = true;
            }
        } else {
            result += ch;
            prevSpace = false;
        }
    }

    if (!result.empty() && result[result.length() - 1] == ' ') {
        result.pop_back();
    }
    return result;
}

bool parseInt(const string& s, int& out) {
    if (s.empty()) {
        return false;
    }

    size_t i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') {
        negative = (s[0] == '-');
        i = 1;
    }
    if (i == s.length()) {
        return false;
    }

    long long acc = 0;
    long long minLimit = numeric_limits<int>::min();
    long long maxLimit = numeric_limits<int>::max();

    for (; i < s.length(); i++) {
        unsigned char c = (unsigned char)s[i];
        if (!isdigit(c)) {
            return false;
        }
        acc = acc * 10 + (c - '0');
        if (!negative && acc > maxLimit) {
            return false;
        }
        if (negative && -acc < minLimit) {
            return false;
        }
    }

    if (negative) {
        out = (int)(-acc);
    } else {
        out = (int)acc;
    }
    return true;
}

bool readInt(const string& prompt, int minVal, int maxVal, int& out) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            cout << CLR_RED << "\nВвід завершено.\n" << CLR_RESET;
            return false;
        }

        string trimmed = normalizeSpaces(line);
        int value = 0;
        if (!parseInt(trimmed, value)) {
            cout << CLR_RED << "[ Помилка вводу. Будь ласка, введіть ціле число. ]\n" << CLR_RESET;
            continue;
        }
        if (value < minVal || value > maxVal) {
            cout << CLR_RED << "[ Помилка: число має бути від " << minVal << " до " << maxVal << ". ]\n" << CLR_RESET;
            continue;
        }

        out = value;
        return true;
    }
}

bool isLatinText(const string& s) {
    for (size_t i = 0; i < s.length(); i++) {
        if (s[i] < 32 || s[i] > 126) {
            return false;
        }
    }
    return true;
}

bool isValidName(const string& s) {
    if (s.empty()) {
        return false;
    }
    unsigned char first = (unsigned char)s[0];
    unsigned char last = (unsigned char)s[s.length() - 1];
    if (!isalpha(first) || !isalpha(last)) {
        return false;
    }
    for (size_t i = 0; i < s.length(); i++) {
        unsigned char c = (unsigned char)s[i];
        if (!isalpha(c) && c != ' ' && c != '-' && c != '\'') {
            return false;
        }
    }
    return true;
}

bool isValidTitle(const string& s) {
    bool hasLetter = false;
    for (size_t i = 0; i < s.length(); i++) {
        unsigned char c = (unsigned char)s[i];
        if (isalpha(c)) {
            hasLetter = true;
        }
    }
    return hasLetter;
}

string readLine(const string& prompt, bool nameOnly = false, size_t maxLen = MAX_TITLE_LEN, bool requireLetter = false) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            return "";
        }

        line = normalizeSpaces(line);
        if (line.empty()) {
            cout << CLR_RED << "[ Поле не може бути порожнім. ]\n" << CLR_RESET;
            continue;
        }
        if (line.length() > maxLen) {
            cout << CLR_RED << "[ Занадто довгий текст (максимум " << maxLen << " символів). ]\n" << CLR_RESET;
            continue;
        }
        if (!isLatinText(line)) {
            cout << CLR_RED << "[ Дозволена лише латиниця. ]\n" << CLR_RESET;
            continue;
        }
        if (nameOnly && !isValidName(line)) {
            cout << CLR_RED << "[ Ім'я: починається і закінчується літерою; лише літери, пробіл, '-' та апостроф. ]\n" << CLR_RESET;
            continue;
        }
        if (requireLetter && !isValidTitle(line)) {
            cout << CLR_RED << "[ Текст має містити хоча б одну латинську літеру. ]\n" << CLR_RESET;
            continue;
        }
        return line;
    }
}


int calcOverdue(int issueDay, int currentDay) {
    int overdue = currentDay - (issueDay + LOAN_DAYS);
    if (overdue < 0) {
        return 0;
    }
    return overdue;
}

long long calcFine(int issueDay, int currentDay) {
    return (long long)calcOverdue(issueDay, currentDay) * FINE_PER_DAY;
}

// Рекурсивний підрахунок суми штрафів по списку позичок
long long totalFine(const LoanNode* node, int day) {
    if (node == nullptr) {
        return 0;
    }
    return calcFine(node->issueDay, day) + totalFine(node->next, day);
}



struct OpNode {
    OperationType type;
    int bookId;
    string readerName;
    int issueDay;
    int opDay;
    OpNode* next;
};

void pushOp(OpNode*& top, OperationType type, int bookId, const string& reader, int issueDay, int opDay) {
    OpNode* newNode = new OpNode;
    newNode->type = type;
    newNode->bookId = bookId;
    newNode->readerName = reader;
    newNode->issueDay = issueDay;
    newNode->opDay = opDay;
    newNode->next = top;

    top = newNode;
}

void freeOps(OpNode*& top) {
    while (top != nullptr) {
        OpNode* toDelete = top;
        top = top->next;
        delete toDelete;
    }
}

void purgeOpsForBook(OpNode*& top, int bookId) {
    OpNode* prev = nullptr;
    OpNode* cur = top;
    while (cur != nullptr) {
        if (cur->bookId == bookId) {
            OpNode* toDelete = cur;
            cur = cur->next;
            if (prev != nullptr) {
                prev->next = cur;
            } else {
                top = cur;
            }
            delete toDelete;
        } else {
            prev = cur;
            cur = cur->next;
        }
    }
}

void printBookCard(const Book& book) {
    char info[128];
    snprintf(info, sizeof(info), "%d/%d прим. (видач: %d)", book.availableCopies, book.totalCopies, book.borrowCount);

    printf("\n\n  +----------Книгу успішно додано----------+\n");
    printf("  | ID #%-34d |\n", book.id);
    printf("  +----------------------------------------+\n");
    printf("  | Назва  : %-29s |\n", book.title.c_str());
    printf("  | Автор  : %-29s |\n", book.author.c_str());
    printf("  | Рік    : %-29d |\n", book.year);
    printf("  | Наявно : %-38s |\n", info);
    printf("  +----------------------------------------+\n\n\n");
}

// 1

void addBook(BookArray& books) {
    int id = 0;
    if (!readInt("> Введіть ID книги (1..9999): ", 1, MAX_ID, id)) {
        return;
    }
    if (findBookIndexById(books, id) != -1) {
        cout << CLR_RED << "[ Помилка: книга з ID " << id << " вже існує. ]\n" << CLR_RESET;
        return;
    }

    string title = readLine("> Введіть назву книги (латиницею, до 22 симв.): ", false, MAX_TITLE_LEN, true);
    if (title.empty()) {
        return;
    }
    string author = readLine("> Введіть автора (латиницею, до 16 симв.): ", true, MAX_AUTHOR_LEN);
    if (author.empty()) {
        return;
    }

    int dupIndex = findDuplicateBook(books, title, author);
    if (dupIndex != -1) {
        cout << CLR_RED << "[ Помилка: така книга вже існує в каталозі (ID #" << books.data[dupIndex].id << "). ]\n" << CLR_RESET;
        return;
    }

    int year = 0;
    if (!readInt("> Введіть рік видання (1450..2026): ", MIN_YEAR, MAX_YEAR, year)) {
        return;
    }

    int totalCopies = 0;
    if (!readInt("> Введіть кількість примірників (1..999): ", 1, MAX_COPIES, totalCopies)) {
        return;
    }

    string preview = "";
    int addPreviewChoice = 0;
    if (!readInt("> Додати перші рядки книги? (1 - Так, 2 - Ні): ", 1, 2, addPreviewChoice)) {
        return;
    }
    if (addPreviewChoice == 1) {
        preview = readLine("> Введіть перші рядки (латиницею, до 200 симв.): ", false, MAX_PREVIEW_LEN, true);
        if (preview.empty()) {
            return;
        }
    }

    Book newBook;
    newBook.id = id;
    newBook.title = title;
    newBook.author = author;
    newBook.year = year;
    newBook.totalCopies = totalCopies;
    newBook.availableCopies = totalCopies;
    newBook.borrowCount = 0;
    newBook.preview = preview;

    pushBook(books, newBook);
    printBookCard(newBook);
}


// 2
void showAllBooks(const BookArray& books) {
    if (books.size == 0) {
        cout << CLR_RED << "  У бібліотеці поки немає книг.\n" << CLR_RESET;
        return;
    }

    printf("  +-------+------------------------+------------------+------+---------+-------+\n");
    printf("  | %-5s | %-27s | %-21s | %-7s | %-13s | %-10s |\n",
           "ID", "Назва", "Автор", "Рік", "Вільних", "Видач");
    printf("  +-------+------------------------+------------------+------+---------+-------+\n");

    for (int i = 0; i < books.size; i++) {
        cout << books.data[i] << "\n";
    }

    printf("  +-------+------------------------+------------------+------+---------+-------+\n");
}



// 4
void issueBook(BookArray& books, LoanNode*& loansHead, OpNode*& undoOp) {
    int id = 0;
    if (!readInt("> ID книги для видачі (1..9999) : ", 1, MAX_ID, id)) {
        return;
    }
    int index = findBookIndexById(books, id);
    if (index == -1) {
        printf("\n  %s[ ! ] Помилка: книгу з ID #%d не знайдено.%s\n\n", CLR_RED, id, CLR_RESET);
        return;
    }

    if (books.data[index].availableCopies <= 0) {
        printf("\n  %s[ ! ] Відмова: немає вільних примірників книги \"%s\".%s\n\n",
               CLR_RED, books.data[index].title.c_str(), CLR_RESET);
        return;
    }

    string readerName = readLine("> Ім'я читача (латиницею)       : ", true, MAX_NAME_LEN);
    if (readerName.empty()) {
        return;
    }
    if (findLoan(loansHead, id, readerName) != nullptr) {
        printf("\n  %s[ ! ] Відмова: у читача %s вже є примірник книги \"%s\".%s\n\n",
               CLR_RED, readerName.c_str(), books.data[index].title.c_str(), CLR_RESET);
        return;
    }
    if (countReaderLoans(loansHead, readerName) >= MAX_BOOKS_PER_READER) {
        printf("\n  %s[ ! ] Відмова: у читача %s вже є %d книги.%s\n\n",
               CLR_RED, readerName.c_str(), MAX_BOOKS_PER_READER, CLR_RESET);
        return;
    }

    int day = 0;
    if (!readInt("> День видачі (1..100000)       : ", 1, MAX_DAY, day)) {
        return;
    }

    books.data[index].availableCopies--;
    books.data[index].borrowCount++;
    addLoan(loansHead, id, readerName, day);
    pushOp(undoOp, OperationType::ISSUE, id, readerName, day, day);

    char copiesInfo[64];
    snprintf(copiesInfo, sizeof(copiesInfo), "%d/%d прим.",
             books.data[index].availableCopies, books.data[index].totalCopies);

    char dueInfo[128];
    snprintf(dueInfo, sizeof(dueInfo), "День %d (повернути до %d)", day, day + LOAN_DAYS);

    printf("\n  %s+---------- Книгу успішно видано ----------+%s\n", CLR_GREEN, CLR_RESET);
    printf("  | Книга   : %-30.30s |\n", books.data[index].title.c_str());
    printf("  | Читач   : %-30.30s |\n", readerName.c_str());
    printf("  | Термін  : %-45s |\n", dueInfo);
    printf("  | Вільних : %-34s |\n", copiesInfo);
    printf("  +------------------------------------------+\n\n");
}


// 3
void findByName(const BookArray& books) {
    string query = readLine("> Назва книги або автор: ");
    if (query.empty()) {
        return;
    }
    query = toLower(query);

    int found = 0;
    for (int i = 0; i < books.size; i++) {
        string lowerTitle = toLower(books.data[i].title);
        string lowerAuthor = toLower(books.data[i].author);

        if (lowerTitle.find(query) != string::npos || lowerAuthor.find(query) != string::npos) {
            if (found == 0) {
                printf("\n  +-------+------------------------+------------------+------+---------+-------+\n");
                printf("  | %-5s | %-27s | %-21s | %-7s | %-13s | %-10s |\n",
                       "ID", "Назва", "Автор", "Рік", "Вільних", "Видач");
                printf("  +-------+------------------------+------------------+------+---------+-------+\n");
            }
            cout << books.data[i] << "\n";
            found++;
        }
    }
    if (found > 0) {
        printf("  +-------+------------------------+------------------+------+---------+-------+\n");
        printf("  %s[ OK ] Знайдено книг: %d%s\n\n", CLR_GREEN, found, CLR_RESET);
    } else {
        printf("\n  %s[ ! ] Книг або авторів за запитом '%s' не знайдено!%s\n\n",
               CLR_RED, query.c_str(), CLR_RESET);
    }
}

// 5
void recieveBook(BookArray& books, LoanNode*& head, OpNode*& undoOp) {
    int id = 0;
    if (!readInt("> ID книги для повернення (1..9999): ", 1, MAX_ID, id)) {
        return;
    }
    int index = findBookIndexById(books, id);
    if (index == -1) {
        printf("\n  %s[ ! ] Помилка: книгу з ID #%d не знайдено.%s\n\n", CLR_RED, id, CLR_RESET);
        return;
    }

    string readerName = readLine("> Ім'я читача (латиницею)          : ", true, MAX_NAME_LEN);
    if (readerName.empty()) {
        return;
    }

    LoanNode* loan = findLoan(head, id, readerName);
    if (loan == nullptr) {
        printf("\n  %s[ ! ] Помилка: у читача %s немає цієї книги.%s\n\n",
               CLR_RED, readerName.c_str(), CLR_RESET);
        return;
    }

    int day = 0;
    if (!readInt("> День повернення (1..100000)      : ", 1, MAX_DAY, day)) {
        return;
    }
    if (day < loan->issueDay) {
        printf("\n  %s[ ! ] Помилка: день повернення (%d) раніше за день видачі (%d).%s\n\n",
               CLR_RED, day, loan->issueDay, CLR_RESET);
        return;
    }

    // копіюємо дані до removeLoan, після нього loan вже видалений (dangling pointer)
    // і імя беремо з позички, щоб у стеку було з тим регістром що при видачі
    int issueDay = loan->issueDay;
    string realName = loan->readerName;
    int overdue = calcOverdue(issueDay, day);
    long long fine = calcFine(issueDay, day);

    removeLoan(head, id, realName, issueDay);
    pushOp(undoOp, OperationType::RETURN, id, realName, issueDay, day);

    books.data[index].availableCopies++;

    char daysInfo[128];
    snprintf(daysInfo, sizeof(daysInfo), "День %d -> День %d", issueDay, day);

    char fineInfo[128];
    snprintf(fineInfo, sizeof(fineInfo), "%d дн. (Штраф: %lld грн)", overdue, fine);

    printf("\n  +--------- Книгу успішно прийнято ---------+\n");
    printf("  | Книга   : %-30.30s |\n", books.data[index].title.c_str());
    printf("  | Читач   : %-30.30s |\n", realName.c_str());
    printf("  | Період  : %-38s |\n", daysInfo);
    printf("  | Борг    : %-40s |\n", fineInfo);
    printf("  +------------------------------------------+\n\n");
}


// 6
void debtorsOnDay(const BookArray& books, LoanNode*& head) {
    int day = 0;
    if (!readInt("> День перевірки (1..100000): ", 1, MAX_DAY, day)) {
        return;
    }
    bool any = false;

    for (LoanNode* cur = head; cur != nullptr; cur = cur->next) {
        int overdue = calcOverdue(cur->issueDay, day);
        if (overdue > 0) {
            // шапку таблиці друкуємо тільки коли знайшли першого боржника
            if (!any) {
                printf("\n  +--------------------+------------------------+------------+------------+\n");
                printf("  | %-23s | %-27s | %-18s | %-15s |\n",
                       "Читач", "Книга", "Простроч.", "Штраф");
                printf("  +--------------------+------------------------+------------+------------+\n");
            }
            any = true;

            int index = findBookIndexById(books, cur->bookId);
            const char* title = "?";
            if (index != -1) {
                title = books.data[index].title.c_str();
            }

            char overdueStr[64];
            snprintf(overdueStr, sizeof(overdueStr), "%d дн.", overdue);

            char fineStr[64];
            snprintf(fineStr, sizeof(fineStr), "%lld грн", calcFine(cur->issueDay, day));

            printf("  | %-18.18s | %-22.22s | %-12s | %-13s |\n",
                   cur->readerName.c_str(), title, overdueStr, fineStr);
        }
    }
    if (!any) {
        printf("\n  %s[ OK ] На день %d боржників немає.%s\n\n", CLR_GREEN, day, CLR_RESET);
    } else {
        printf("  +--------------------+------------------------+------------+------------+\n");
        printf("  %s[ ! ] Загальна сума штрафів на день %d: %lld грн%s\n\n",
               CLR_RED, day, totalFine(head, day), CLR_RESET);
    }
}

// 7
// лідерів може бути кілька з однаковою кількістю видач, тому друкуємо всіх а не першу
void bestSeller(const BookArray& books) {
    int maxCount = 0;
    for (int i = 0; i < books.size; i++) {
        if (books.data[i].borrowCount > maxCount) {
            maxCount = books.data[i].borrowCount;
        }
    }

    if (maxCount == 0) {
        printf("  %s[ ! ] Видач ще не було.%s\n\n", CLR_RED, CLR_RESET);
        return;
    }

    char countInfo[128];
    snprintf(countInfo, sizeof(countInfo), "%d раз(ів)", maxCount);

    for (int i = 0; i < books.size; i++) {
        if (books.data[i].borrowCount == maxCount) {
            printf("  %s+---------- Лідер читацького рейтингу ----------+%s\n", CLR_GREEN, CLR_RESET);
            printf("  | ID      : #%-34d |\n", books.data[i].id);
            printf("  | Назва   : %-35.36s |\n", books.data[i].title.c_str());
            printf("  | Автор   : %-35.36s |\n", books.data[i].author.c_str());
            printf("  | Видано  : %-40s |\n", countInfo);
            printf("  +-----------------------------------------------+\n\n");
        }
    }
}

// 8 сортування вибором
void sortByYear(BookArray& books, bool asc = true) {
    if (books.size == 0) {
        cout << CLR_RED << "Список книг порожній." << CLR_RESET << endl;
        return;
    }

    for (int i = 0; i < books.size - 1; i++) {
        int targetIndex = i;
        for (int j = i + 1; j < books.size; j++) {
            if (asc) {
                if (books.data[j].year < books.data[targetIndex].year) {
                    targetIndex = j;
                }
            } else {
                if (books.data[j].year > books.data[targetIndex].year) {
                    targetIndex = j;
                }
            }
        }
        if (targetIndex != i) {
            Book temp = books.data[i];
            books.data[i] = books.data[targetIndex];
            books.data[targetIndex] = temp;
        }
    }
    cout << CLR_GREEN << "Книги відсортовано за роком видання." << CLR_RESET << endl;
    showAllBooks(books);
}

// 9
void deleteBook(BookArray& books, OpNode*& undoOp) {
    int id = 0;
    if (!readInt("> ID книги для видалення (1..9999): ", 1, MAX_ID, id)) {
        return;
    }
    int index = findBookIndexById(books, id);
    if (index == -1) {
        printf("\n%s[ ! ] Помилка: книгу з ID #%d не знайдено!%s\n\n", CLR_RED, id, CLR_RESET);
        return;
    }
    // якщо є хоч один примірник на руках - не даємо видалити, інакше позички повиснуть без книги
    if (books.data[index].availableCopies != books.data[index].totalCopies) {
        printf("\n  %s[ ! ] Відмова: книга \"%s\" зараз на руках (%d/%d вільних).%s\n\n",
               CLR_RED,
               books.data[index].title.c_str(),
               books.data[index].availableCopies,
               books.data[index].totalCopies,
               CLR_RESET);
        return;
    }
    string title = books.data[index].title;
    removeBookAt(books, index);
    purgeOpsForBook(undoOp, id);

    printf("\n  %s+---------- Книгу видалено з фонду ----------+%s\n", CLR_GREEN, CLR_RESET);
    printf("  | ID     : #%-32d |\n", id);
    printf("  | Назва  : %-33.33s |\n", title.c_str());
    printf("  | Статус : %-49s |\n", "Списано з каталогу");
    printf("  +--------------------------------------------+\n\n");
}

// 10
// undo = дістаємо верх стеку і робимо протилежну дію
// скасувати можна не завжди, стан міг змінитись (книгу видалили, ліміт читача і тд)
// тому перед відкатом все перевіряємо
void undoLastOperation(BookArray& books, LoanNode*& loansHead, OpNode*& undoOp) {
    if (undoOp == nullptr) {
        cout << CLR_RED << "Немає операцій для скасування!" << CLR_RESET << endl;
        return;
    }

    OpNode* op = undoOp;
    undoOp = op->next;
    int index = findBookIndexById(books, op->bookId);

    if (index == -1) {
        cout << CLR_RED << "Неможливо скасувати: книгу вже видалено.\n" << CLR_RESET;
    } else if (op->type == OperationType::ISSUE) {
        if (removeLoan(loansHead, op->bookId, op->readerName, op->issueDay)) {
            books.data[index].availableCopies++;
            books.data[index].borrowCount--;
            cout << CLR_GREEN << "Скасовано операцію " << op->type << " (книга " << op->bookId << ", читач " << op->readerName << ").\n" << CLR_RESET;
        } else {
            cout << CLR_RED << "Неможливо скасувати: позичку не знайдено.\n" << CLR_RESET;
        }
    } else {
        if (books.data[index].availableCopies <= 0) {
            cout << CLR_RED << "Неможливо скасувати: немає вільних примірників.\n" << CLR_RESET;
        } else if (countReaderLoans(loansHead, op->readerName) >= MAX_BOOKS_PER_READER) {
            cout << CLR_RED << "Неможливо скасувати: у читача " << op->readerName << " вже є " << MAX_BOOKS_PER_READER << " книги.\n" << CLR_RESET;
        } else {
            addLoan(loansHead, op->bookId, op->readerName, op->issueDay);
            books.data[index].availableCopies--;
            cout << CLR_GREEN << "Скасовано операцію " << op->type << " (книга " << op->bookId << ", читач " << op->readerName << ").\n" << CLR_RESET;
        }
    }

    delete op;
}

// 11
void readBookPreview(const BookArray& books) {
    if (books.size == 0) {
        cout << CLR_RED << "  У бібліотеці поки немає книг.\n\n" << CLR_RESET;
        return;
    }

    int id = 0;
    if (!readInt("> Введіть ID книги для читання (1..9999): ", 1, MAX_ID, id)) {
        return;
    }

    int index = findBookIndexById(books, id);
    if (index == -1) {
        printf("\n  %s[ ! ] Помилка: книгу з ID #%d не знайдено.%s\n\n", CLR_RED, id, CLR_RESET);
        return;
    }

    if (books.data[index].preview.empty()) {
        printf("\n  %s[ ! ] Для книги \"%s\" перші рядки не додано.%s\n\n",
               CLR_YELLOW, books.data[index].title.c_str(), CLR_RESET);
        return;
    }

    printf("\n  %s+---------------- Перші рядки книги ----------------+%s\n", CLR_CYAN, CLR_RESET);
    printf("  | Книга : %-41.41s |\n", books.data[index].title.c_str());
    printf("  | Автор : %-41.41s |\n", books.data[index].author.c_str());
    printf("  +---------------------------------------------------+\n");

    const string& text = books.data[index].preview;
    for (size_t pos = 0; pos < text.length(); pos += 49) {
        string chunk = text.substr(pos, 49);
        printf("  | %-49s |\n", chunk.c_str());
    }

    printf("  +---------------------------------------------------+\n\n");
}

// 12
void showBooksStatus(const BookArray& books, const LoanNode* loansHead) {
    if (books.size == 0) {
        cout << CLR_RED << "  У бібліотеці поки немає книг.\n\n" << CLR_RESET;
        return;
    }

    int currentDay = 0;
    if (!readInt("> Введіть поточний день (1..100000): ", 1, MAX_DAY, currentDay)) {
        return;
    }

    printf("\n  +-------+------------------------+---------+--------------------+----------------+\n");
    printf("  | %-5s | %-27s | %-14s | %-29s | %-21s |\n",
           "ID", "Назва", "Вільних", "Статус / Читач", "На руках");
    printf("  +-------+------------------------+---------+--------------------+----------------+\n");

    for (int i = 0; i < books.size; i++) {
        const Book& book = books.data[i];
        char copies[32];
        snprintf(copies, sizeof(copies), "%d/%d", book.availableCopies, book.totalCopies);

        if (book.availableCopies == book.totalCopies) {
            printf("  | #%-4d | %-22.22s | %-7s | %s%-24s%s | %-14s |\n",
                   book.id, book.title.c_str(), copies,
                   CLR_GREEN, "Вільна", CLR_RESET, "-");
        } else {
            bool printedLoan = false;
            for (const LoanNode* cur = loansHead; cur != nullptr; cur = cur->next) {
                if (cur->bookId == book.id) {
                    printedLoan = true;
                    char heldInfo[64];
                    if (currentDay >= cur->issueDay) {
                        int daysHeld = currentDay - cur->issueDay;
                        snprintf(heldInfo, sizeof(heldInfo), "%d дн.", daysHeld);
                        printf("  | #%-4d | %-22.22s | %-7s | %-18.18s | %-16s |\n",
                               book.id, book.title.c_str(), copies,
                               cur->readerName.c_str(), heldInfo);
                    } else {
                        snprintf(heldInfo, sizeof(heldInfo), "з дня %d", cur->issueDay);
                        printf("  | #%-4d | %-22.22s | %-7s | %-18.18s | %-18s |\n",
                               book.id, book.title.c_str(), copies,
                               cur->readerName.c_str(), heldInfo);
                    }
                }
            }
            if (!printedLoan) {
                printf("  | #%-4d | %-22.22s | %-7s | %s%-25s%s | %-14s |\n",
                       book.id, book.title.c_str(), copies,
                       CLR_YELLOW, "На руках", CLR_RESET, "-");
            }
        }
    }

    printf("  +-------+------------------------+---------+--------------------+----------------+\n\n");
}

void printAddBookHeader() {
    printf("\n                      .---------.\n");
    printf("                     /         /|      _\n");
    printf("                    +---------+ |    _| |_\n");
    printf("                    |  ~~~~~  | |   |_   _|\n");
    printf("                    |  ~~~~~  | |     |_|\n");
    printf("                    |         |/\n");
    printf("                    +---------+\n");
    printf("                 [ Додавання книги ]\n\n");
}

void printAllBooksHeader() {
    printf("\n\n");
    printf("                               _____   _____   _____   \n");
    printf("                              /    /| /    /| /    /|   \n");
    printf("                             +----+ |+----+ |+----+ |    \n");
    printf("                             | ~~ | || ~~ | || ~~ | |   \n");
    printf("                             | C+ | || AI | || DB | |   \n");
    printf("                             |    | ||    | ||    | |  \n");
    printf("                             |____|/ |____|/ |____|/  \n");
    printf("                         ==============================\n");
    printf("                        [  Каталог / Всі книги у фонді  ]\n\n");
}

void printSearchBookHeader() {
    printf("\n\n\n       .---------.\n");
    printf("      /         /|     .---.\n");
    printf("     +---------+ |    /     \\\n");
    printf("     |  ~~~~~  | |   |   ?   |\n");
    printf("     |  ~~~~~  | |    \\     /\n");
    printf("     |         |/      '---'\\\n");
    printf("     +---------+             \\\n");
    printf("     [ Пошук книги у фонді ]\n\n");
}

void printIssueBookHeader() {
    printf("\n\n\n       .---------.\n");
    printf("      /         /|      __\n");
    printf("     +---------+ |    __\\ \\\n");
    printf("     |  ~~~~~  | |   |___  \\\n");
    printf("     |  ~~~~~  | |      /  /\n");
    printf("     |         |/      /_ /\n");
    printf("     +---------+\n");
    printf("    [ Видача книги читачу ]\n\n");
}

void printReturnBookHeader() {
    printf("\n\n\n       .---------.\n");
    printf("      /         /|       __\n");
    printf("     +---------+ |      / /__\n");
    printf("     |  ~~~~~  | |     /  ___|\n");
    printf("     |  ~~~~~  | |     \\_ \\\n");
    printf("     |         |/        \\_\\\n");
    printf("     +---------+\n");
    printf("   [ Повернення книги у фонд ]\n\n");
}

void printDebtorsHeader() {
    printf("\n\n\n                    .---------.\n");
    printf("                   /         /|      _ \n");
    printf("                  +---------+ |     | |\n");
    printf("                  |  ~~~~~  | |     | |\n");
    printf("                  |  ~~~~~  | |     |_|\n");
    printf("                  |         |/      (_)\n");
    printf("                  +---------+\n");
    printf("                  [ Перевірка боржників ]\n\n");
}

void printBestSellerHeader() {
    printf("\n\n\n                 .---------.\n");
    printf("                /         /|      /\\\n");
    printf("               +---------+ |   __/  \\__\n");
    printf("               |  ~~~~~  | |   \\  **  /\n");
    printf("               |  ~~~~~  | |    /_  _\\\n");
    printf("               |         |/       \\/\n");
    printf("               +---------+\n");
    printf("              [ Найпопулярніша книга ]\n\n");
}

void printSortBooksHeader() {
    printf("\n\n\n       .---------.\n");
    printf("      /         /|     /\\  |\n");
    printf("     +---------+ |    /  \\ |\n");
    printf("     |  ~~~~~  | |     ||  |\n");
    printf("     |  ~~~~~  | |     || \\ /\n");
    printf("     |         |/      ||  V\n");
    printf("     +---------+\n");
    printf("   [ Сортування за роком ]\n\n");
}

void printDeleteBookHeader() {
    printf("\n\n\n       .---------.\n");
    printf("      /         /|    \\ \\ / /\n");
    printf("     +---------+ |     \\ V /\n");
    printf("     |  ~~~~~  | |     / . \\\n");
    printf("     |  ~~~~~  | |    /_/ \\_\\\n");
    printf("     |         |/\n");
    printf("     +---------+\n");
    printf("     [ Видалення книги ]\n\n");
}

void printUndoHeader() {
    printf("\n\n\n       .---------.\n");
    printf("      /         /|     .----.\n");
    printf("     +---------+ |    /  _   \\\n");
    printf("     |  ~~~~~  | |   <==| |   |\n");
    printf("     |  ~~~~~  | |        |__/\n");
    printf("     |         |/\n");
    printf("     +---------+\n");
    printf("   [ Скасування останньої дії ]\n\n");
}

void printPreviewHeader() {
    printf("\n\n\n       .---------.\n");
    printf("      /         /|      ___\n");
    printf("     +---------+ |     /  /|\n");
    printf("     |  ~~~~~  | |    +--+ |\n");
    printf("     |  ~~~~~  | |    |~~|/\n");
    printf("     |         |/     +--+\n");
    printf("     +---------+\n");
    printf("   [ Читання перших рядків ]\n\n");
}

void printStatusHeader() {
    printf("\n\n\n       .---------.\n");
    printf("      /         /|     [ i ]\n");
    printf("     +---------+ |     -----\n");
    printf("     |  ~~~~~  | |     ~ ~ ~\n");
    printf("     |  ~~~~~  | |     -----\n");
    printf("     |         |/\n");
    printf("     +---------+\n");
    printf("     [ Статус усіх книг ]\n\n");
}

void printSplashScreen() {
    printf("\n");
    printf("   +---------------------------------------------------------------------------+\n");
    printf("   |  *      .       *        .---------*---------.        *       .      *    |\n");
    printf("   |   .---------------------.|    *    |   _.-.  |   *         .     _     .  |\n");
    printf("   |   |  ___   ___   ___    ||  .      |  (  (   |        .         (@)       |\n");
    printf("   |   | |   | |   | |   |   ||         |   '-'   |   *              \\   @)    |\n");
    printf("   |   | |C++| |AI | |DB |   ||---------+---------|     .---.        \\ | /     |\n");
    printf("   |   | |___| |___| |___|   ||    .    |    *    |    /     \\       [___]     |\n");
    printf("   |   |=====================||  *      |       . |   /_______\\      |   |     |\n");
    printf("   |   |    ___     ___      |'---------+---------'       |          |___|     |\n");
    printf("   |   |   /  /|   /  /|     |    *            .          |     .-------.      |\n");
    printf("   |   |  +--+ |  +--+ |     |         .                 _|_   /  /   \\  \\     |\n");
    printf("   |   |  |  |/   |  |/      |   .            *         [___] |__/     \\__|    |\n");
    printf("   |   |=====================|                    =============================|\n");
    printf("   |   |  ___   ___   ___    |     *        .      | |                         |\n");
    printf("   |   | |   | |   | |   |   |                     | |      *             .    |\n");
    printf("   |   | | ~ | | ~ | | ~ |   |   .          *      | |            .            |\n");
    printf("   |   | |___| |___| |___|   |                     | |      .             *    |\n");
    printf("   |   '---------------------'     *        .      |_|                         |\n");
    printf("   |        *             .               *               .             *      |\n");
    printf("   +===========================================================================+\n");
    printf("   |  ____   ___  ____  __  __     _     ___ ____  ____      _    ____  __   __|\n");
    printf("   | |  _ \\ / _ \\|  _ \\|  \\/  |   | |   |_ _| __ )|  _ \\    / \\  |  _ \\ \\ \\ / /|\n");
    printf("   | | | | | | | | |_) | |\\/| |   | |    | ||  _ \\| |_) |  / _ \\ | |_) | \\ V / |\n");
    printf("   | | |_| | |_| |  _ <| |  | |   | |___ | || |_) |  _ <  / ___ \\|  _ <   | |  |\n");
    printf("   | |____/ \\___/|_| \\_\\_|  |_|   |_____|___|____/|_| \\_\\/_/   \\_\\_| \\_\\  |_|  |\n");
    printf("   +---------------------------------------------------------------------------+\n\n");
}

void printMainMenu() {
    printf("\n");
    printf("%s      ________________________   ________________________%s\n", CLR_GRAY, CLR_RESET);
    printf("%s  .-/|                        \\ /                        |\\-.%s\n", CLR_GRAY, CLR_RESET);
    printf("%s  ||||  %s%-29s%s |  %s%-31s%s ||||%s\n",
           CLR_GRAY, CLR_YELLOW, "[ КАТАЛОГ ]", CLR_GRAY, CLR_YELLOW, "[ АБОНЕМЕНТ ]", CLR_GRAY, CLR_RESET);
    printf("%s  ||||%s  %-33s %s|%s  %-33s %s||||%s\n",
           CLR_GRAY, CLR_RESET, "1. Додати книгу", CLR_GRAY, CLR_RESET, "4. Видати книгу", CLR_GRAY, CLR_RESET);
    printf("%s  ||||%s  %-30s %s|%s  %-35s %s||||%s\n",
           CLR_GRAY, CLR_RESET, "2. Всі книги", CLR_GRAY, CLR_RESET, "5. Прийняти книгу", CLR_GRAY, CLR_RESET);
    printf("%s  ||||%s  %-33s %s|%s  %-37s %s||||%s\n",
           CLR_GRAY, CLR_RESET, "3. Знайти книгу", CLR_GRAY, CLR_RESET, "6. Боржники на день", CLR_GRAY, CLR_RESET);
    printf("%s  ||||                        |                        ||||%s\n", CLR_GRAY, CLR_RESET);
    printf("%s  ||||  %s%-31s%s |  %s%-32s%s ||||%s\n",
           CLR_GRAY, CLR_YELLOW, "[ КЕРУВАННЯ ]", CLR_GRAY, CLR_YELLOW, "[ РЕЙТИНГ / ДІЇ ]", CLR_GRAY, CLR_RESET);
    printf("%s  ||||%s  %-39s %s|%s  %-31s %s||||%s\n",
           CLR_GRAY, CLR_RESET, "8. Сортувати за роком", CLR_GRAY, CLR_RESET, "7. Бестселер", CLR_GRAY, CLR_RESET);
    printf("%s  ||||  %s%-35s%s |%s  %-34s %s||||%s\n",
           CLR_GRAY, CLR_RED, "9. Видалити книгу", CLR_GRAY, CLR_RESET, "10. Скасувати дію", CLR_GRAY, CLR_RESET);
    printf("%s  ||||%s  %-32s %s|%s  %-32s %s||||%s\n",
           CLR_GRAY, CLR_CYAN, "11. Перші рядки", CLR_GRAY, CLR_CYAN, "12. Статус книг", CLR_GRAY, CLR_RESET);
    printf("%s  ||||                        |  %s%-27s%s ||||%s\n",
           CLR_GRAY, CLR_RED, "0. Вихід", CLR_GRAY, CLR_RESET);
    printf("%s  ||||________________________V________________________||||%s\n", CLR_GRAY, CLR_RESET);
    printf("%s  ||/========================/ \\========================\\||%s\n", CLR_GRAY, CLR_RESET);
    printf("%s  '-------------------------~___~-------------------------'%s\n", CLR_GRAY, CLR_RESET);
}

// видача без перевірок, тільки для тестових даних
void seedIssue(BookArray& books, LoanNode*& head, OpNode*& undoOp, int id, const string& reader, int day) {
    int index = findBookIndexById(books, id);
    books.data[index].availableCopies--;
    books.data[index].borrowCount++;
    addLoan(head, id, reader, day);
    pushOp(undoOp, OperationType::ISSUE, id, reader, day, day);
}

// тестові дані: 2 книги і 3 позички
void loadTestData(BookArray& books, LoanNode*& head, OpNode*& undoOp) {
    Book b1;
    b1.id = 1;
    b1.title = "Kobzar";
    b1.author = "Shevchenko";
    b1.year = 1840;
    b1.totalCopies = 2;
    b1.availableCopies = 2;
    b1.borrowCount = 0;
    b1.preview = "Reve ta stohne Dnipr shyrokyi, serdytyi viter zavyva, dodolu verby hne vysoki, horyamy khvyli pidiyma.";
    pushBook(books, b1);

    Book b2;
    b2.id = 2;
    b2.title = "Clean Code";
    b2.author = "Martin";
    b2.year = 2008;
    b2.totalCopies = 1;
    b2.availableCopies = 1;
    b2.borrowCount = 0;
    b2.preview = "Clean code is simple and direct. Clean code reads like well-written prose and never obscures the designer's intent.";
    pushBook(books, b2);

    seedIssue(books, head, undoOp, 1, "Ann", 1);
    seedIssue(books, head, undoOp, 2, "Ann", 1);
    seedIssue(books, head, undoOp, 1, "Bob", 3);
}

int main() {
    // false = стартуємо з порожньою бібліотекою
    const bool USE_TEST_DATA = true;

    BookArray books;
    initBookArray(books);

    LoanNode* loansHead = nullptr;
    OpNode* undoTop = nullptr;
    bool running = true;

    if (USE_TEST_DATA) {
        loadTestData(books, loansHead, undoTop);
    }

    printSplashScreen();

    while (running) {
       
        printMainMenu();

        int choice = 0;
        if (!readInt("Оберіть пункт меню (0..12): ", 0, 12, choice)) {
            running = false;
            break;
        }

        switch (choice) {
        case 0:
            cout << "Вихід з програми...\n";
            running = false;
            break;
        case 1:
            printAddBookHeader();
            addBook(books);
            break;
        case 2:
            printAllBooksHeader();
            showAllBooks(books);
            break;
        case 3:
            printSearchBookHeader();
            findByName(books);
            break;
        case 4:
            printIssueBookHeader();
            issueBook(books, loansHead, undoTop);
            break;
        case 5:
            printReturnBookHeader();
            recieveBook(books, loansHead, undoTop);
            break;
        case 6:
            printDebtorsHeader();
            debtorsOnDay(books, loansHead);
            break;
        case 7:
            printBestSellerHeader();
            bestSeller(books);
            break;
        case 8: {
            printSortBooksHeader();
            printf("  +--------------------------------------+\n");
            printf("  | %-48s |\n", "1. За зростанням (старіші -> новіші)");
            printf("  | %-47s |\n", "2. За спаданням  (новіші -> старіші)");
            printf("  +--------------------------------------+\n");

            int sortChoice = 0;
            if (!readInt("> Оберіть напрямок сортування (1..2): ", 1, 2, sortChoice)) {
                break;
            }
            sortByYear(books, sortChoice == 1);
            break;
        }
        case 9:
            printDeleteBookHeader();
            deleteBook(books, undoTop);
            break;
        case 10:
            printUndoHeader();
            undoLastOperation(books, loansHead, undoTop);
            break;
        case 11:
            printPreviewHeader();
            readBookPreview(books);
            break;
        case 12:
            printStatusHeader();
            showBooksStatus(books, loansHead);
            break;
        default:
            cout << CLR_RED << "Невідомий пункт меню. Спробуйте ще раз.\n" << CLR_RESET;
        }
    }

    freeLoans(loansHead);
    freeBookArray(books);
    freeOps(undoTop);

    cout << CLR_GREEN << "Пам'ять звільнено. До побачення!\n" << CLR_RESET;
    return 0;
}
