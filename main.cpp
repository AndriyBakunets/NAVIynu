#include <iostream>
#include <limits>
#include <string>
#include <cctype>
#include <cstdio>
using namespace std;

// правила бібліотеки, міняти тут
const int LOAN_DAYS = 14;
const int FINE_PER_DAY = 2;
const int MAX_BOOKS_PER_READER = 3;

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
};

ostream& operator<<(ostream& os, const Book& book) {
    char copies[64];
    snprintf(copies, sizeof(copies), "%d/%d", book.availableCopies, book.totalCopies);

    // %-22.22s ще й обрізає довгі назви, інакше таблиця їде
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

// свій динамічний масив замість vector
// коли місця нема - capacity x2 і копіюємо все в новий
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

// просто зсуваємо все що справа на одну позицію вліво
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

// односпиской список позичок, новий вузол ставимо на початок (так швидше, O(1))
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

// імена порівнюємо без урахування регістру, Ann і ann це один читач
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

// issueDay теж перевіряємо, бо один читач може взяти 2 примірники однієї книги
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

// перевіряємо що після числа одразу кінець рядка, щоб "12abc" не пройшло
int readInt(const string& prompt) {
    int value = 0;
    while (true) {
        cout << prompt;
        if (cin >> value && cin.peek() == '\n') {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        if (cin.eof()) {
            cout << "\nВвід завершено.\n";
            return 0;
        }
        cout << "[ Помилка вводу. Будь ласка, введіть ціле число. ]\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

string trimSpaces(const string& s) {
    size_t start = 0;
    while (start < s.length() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) {
        start++;
    }
    if (start == s.length()) {
        return "";
    }

    size_t end = s.length() - 1;
    while (end > start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r')) {
        end--;
    }

    return s.substr(start, end - start + 1);
}

// тільки латиниця бо кирилиця в utf-8 це по 2 байти і printf ламає вирівнювання таблиць
bool isLatinText(const string& s) {
    for (size_t i = 0; i < s.length(); i++) {
        if (s[i] < 32 || s[i] > 126) {
            return false;
        }
    }
    return true;
}

bool isValidName(const string& s) {
    bool hasLetter = false;
    for (size_t i = 0; i < s.length(); i++) {
        unsigned char c = (unsigned char)s[i];
        if (isalpha(c)) {
            hasLetter = true;
        } else if (c != ' ' && c != '-' && c != '\'') {
            return false;
        }
    }
    return hasLetter;
}

string readLine(const string& prompt, bool nameOnly = false) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            return "";
        }

        line = trimSpaces(line);
        if (line.empty()) {
            cout << "[ Поле не може бути порожнім. ]\n";
            continue;
        }
        if (!isLatinText(line)) {
            cout << "[ Дозволена лише латиниця. ]\n";
            continue;
        }
        if (nameOnly && !isValidName(line)) {
            cout << "[ Ім'я: лише літери, пробіл, '-' та апостроф. ]\n";
            continue;
        }
        return line;
    }
}

// прострочка рахуеться після issueDay + LOAN_DAYS, в останній день ще без штрафу
int calcOverdue(int issueDay, int currentDay) {
    int overdue = currentDay - (issueDay + LOAN_DAYS);
    if (overdue < 0) {
        return 0;
    }
    return overdue;
}

int calcFine(int issueDay, int currentDay) {
    return calcOverdue(issueDay, currentDay) * FINE_PER_DAY;
}

// Рекурсивний підрахунок суми штрафів по списку позичок
int totalFine(const LoanNode* node, int day) {
    if (node == nullptr) {
        return 0;
    }
    return calcFine(node->issueDay, day) + totalFine(node->next, day);
}

// стек для undo, остання операція завжди зверху
// зберігаємо issueDay щоб при скасуванні повернення відновити позичку з тією ж датою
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

void addBook(BookArray& books) {
    int id = readInt("> Введіть ID книги (додатне ціле число): ");
    if (id <= 0) {
        cout << "[ Помилка: ID має бути більшим за 0. ]\n";
        return;
    }
    if (findBookIndexById(books, id) != -1) {
        cout << "[ Помилка: книга з ID " << id << " вже існує. ]\n";
        return;
    }

    string title = readLine("> Введіть назву книги (латиницею): ");
    if (title.empty()) {
        return;
    }
    string author = readLine("> Введіть автора (латиницею): ", true);
    if (author.empty()) {
        return;
    }
    int year = readInt("> Введіть рік видання: ");
    if (year <= 0) {
        cout << "[ Помилка: рік має бути додатним. ]\n";
        return;
    }

    int totalCopies = readInt("> Введіть кількість примірників: ");
    if (totalCopies <= 0) {
        cout << "[ Помилка: кількість примірників має бути не менше 1. ]\n";
        return;
    }

    Book newBook;
    newBook.id = id;
    newBook.title = title;
    newBook.author = author;
    newBook.year = year;
    newBook.totalCopies = totalCopies;
    newBook.availableCopies = totalCopies;
    newBook.borrowCount = 0;

    pushBook(books, newBook);
    printBookCard(newBook);
}

void showAllBooks(const BookArray& books) {
    if (books.size == 0) {
        cout << "  У бібліотеці поки немає книг.\n";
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

// порядок перевірок важливий: спочатку книга і примірники, потім читач і ліміт, день в кінці
// і тільки після всіх перевірок щось змінюємо
void issueBook(BookArray& books, LoanNode*& loansHead, OpNode*& undoOp) {
    int id = readInt("> ID книги для видачі       : ");
    int index = findBookIndexById(books, id);
    if (index == -1) {
        printf("\n  [ ! ] Помилка: книгу з ID #%d не знайдено.\n\n", id);
        return;
    }

    if (books.data[index].availableCopies <= 0) {
        printf("\n  [ ! ] Відмова: немає вільних примірників книги \"%s\".\n\n",
               books.data[index].title.c_str());
        return;
    }

    string readerName = readLine("> Ім'я читача (латиницею)  : ", true);
    if (readerName.empty()) {
        return;
    }
    if (countReaderLoans(loansHead, readerName) >= MAX_BOOKS_PER_READER) {
        printf("\n  [ ! ] Відмова: у читача %s вже є %d книги.\n\n",
               readerName.c_str(), MAX_BOOKS_PER_READER);
        return;
    }

    int day = readInt("> День видачі (ціле > 0)   : ");
    if (day <= 0) {
        printf("\n  [ ! ] Помилка: день має бути більшим за 0.\n\n");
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

    printf("\n  +---------- Книгу успішно видано ----------+\n");
    printf("  | Книга   : %-30.30s |\n", books.data[index].title.c_str());
    printf("  | Читач   : %-30.30s |\n", readerName.c_str());
    printf("  | Термін  : %-42s |\n", dueInfo);
    printf("  | Вільних : %-34s |\n", copiesInfo);
    printf("  +------------------------------------------+\n\n");
}

// пошук по частині назви або автора, без регістру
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
        printf("  [ OK ] Знайдено книг: %d\n\n", found);
    } else {
        printf("\n  [ ! ] Книг або авторів за запитом '%s' не знайдено!\n\n", query.c_str());
    }
}

void recieveBook(BookArray& books, LoanNode*& head, OpNode*& undoOp) {
    int id = readInt("> ID книги для повернення   : ");
    int index = findBookIndexById(books, id);
    if (index == -1) {
        printf("\n  [ ! ] Помилка: книгу з ID #%d не знайдено.\n\n", id);
        return;
    }

    string readerName = readLine("> Ім'я читача (латиницею)   : ", true);
    if (readerName.empty()) {
        return;
    }

    int day = readInt("> День повернення (ціле > 0): ");
    if (day <= 0) {
        printf("\n  [ ! ] Помилка: день має бути більшим за 0.\n\n");
        return;
    }

    LoanNode* loan = findLoan(head, id, readerName);
    if (loan == nullptr) {
        printf("\n  [ ! ] Помилка: у читача %s немає цієї книги.\n\n", readerName.c_str());
        return;
    }
    if (day < loan->issueDay) {
        printf("\n  [ ! ] Помилка: день повернення (%d) раніше за день видачі (%d).\n\n", day, loan->issueDay);
        return;
    }

    // копіюємо дані до removeLoan, після нього loan вже видалений (dangling pointer)
    // і імя беремо з позички, щоб у стеку було з тим регістром що при видачі
    int issueDay = loan->issueDay;
    string realName = loan->readerName;
    int overdue = calcOverdue(issueDay, day);
    int fine = calcFine(issueDay, day);

    removeLoan(head, id, realName, issueDay);
    pushOp(undoOp, OperationType::RETURN, id, realName, issueDay, day);

    books.data[index].availableCopies++;

    char daysInfo[128];
    snprintf(daysInfo, sizeof(daysInfo), "День %d -> День %d", issueDay, day);

    char fineInfo[128];
    snprintf(fineInfo, sizeof(fineInfo), "%d дн. (Штраф: %d грн)", overdue, fine);

    printf("\n  +--------- Книгу успішно прийнято ---------+\n");
    printf("  | Книга   : %-30.30s |\n", books.data[index].title.c_str());
    printf("  | Читач   : %-30.30s |\n", realName.c_str());
    printf("  | Період  : %-38s |\n", daysInfo);
    printf("  | Борг    : %-40s |\n", fineInfo);
    printf("  +------------------------------------------+\n\n");
}

void debtorsOnDay(const BookArray& books, LoanNode*& head) {
    int day = readInt("> День перевірки (ціле > 0): ");
    if (day <= 0) {
        printf("\n  [ ! ] Помилка: день має бути більшим за 0.\n\n");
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
            snprintf(fineStr, sizeof(fineStr), "%d грн", overdue * FINE_PER_DAY);

            printf("  | %-18.18s | %-22.22s | %-12s | %-13s |\n",
                   cur->readerName.c_str(), title, overdueStr, fineStr);
        }
    }
    if (!any) {
        printf("\n  [ OK ] На день %d боржників немає.\n\n", day);
    } else {
        printf("  +--------------------+------------------------+------------+------------+\n");
        printf("  [ ! ] Загальна сума штрафів на день %d: %d грн\n\n", day, totalFine(head, day));
    }
}

// лідерів може бути кілька з однаковою кількістю видач, тому друкуємо всіх а не першу
void bestSeller(const BookArray& books) {
    int maxCount = 0;
    for (int i = 0; i < books.size; i++) {
        if (books.data[i].borrowCount > maxCount) {
            maxCount = books.data[i].borrowCount;
        }
    }

    if (maxCount == 0) {
        printf("  [ ! ] Видач ще не було.\n\n");
        return;
    }

    char countInfo[128];
    snprintf(countInfo, sizeof(countInfo), "%d раз(ів)", maxCount);

    for (int i = 0; i < books.size; i++) {
        if (books.data[i].borrowCount == maxCount) {
            printf("  +---------- Лідер читацького рейтингу ----------+\n");
            printf("  | ID      : #%-34d |\n", books.data[i].id);
            printf("  | Назва   : %-35.36s |\n", books.data[i].title.c_str());
            printf("  | Автор   : %-35.36s |\n", books.data[i].author.c_str());
            printf("  | Видано  : %-40s |\n", countInfo);
            printf("  +-----------------------------------------------+\n\n");
        }
    }
}

// сортування вибором, масив міняється прямо на місці
void sortByYear(BookArray& books, bool asc = true) {
    if (books.size == 0) {
        cout << "Список книг порожній." << endl;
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
    cout << "Книги відсортовано за роком видання." << endl;
    showAllBooks(books);
}

void deleteBook(BookArray& books) {
    int id = readInt("> ID книги для видалення    : ");
    int index = findBookIndexById(books, id);
    if (index == -1) {
        printf("\n[ ! ] Помилка: книгу з ID #%d не знайдено!\n\n", id);
        return;
    }
    // якщо є хоч один примірник на руках - не даємо видалити, інакше позички повиснуть без книги
    if (books.data[index].availableCopies != books.data[index].totalCopies) {
        printf("\n  [ ! ] Відмова: книга \"%s\" зараз на руках (%d/%d вільних).\n\n",
               books.data[index].title.c_str(),
               books.data[index].availableCopies,
               books.data[index].totalCopies);
        return;
    }
    string title = books.data[index].title;
    removeBookAt(books, index);

    printf("\n  +---------- Книгу видалено з фонду ----------+\n");
    printf("  | ID     : #%-32d |\n", id);
    printf("  | Назва  : %-33.33s |\n", title.c_str());
    printf("  | Статус : %-49s |\n", "Списано з каталогу");
    printf("  +--------------------------------------------+\n\n");
}

// undo = дістаємо верх стеку і робимо протилежну дію
// скасувати можна не завжди, стан міг змінитись (книгу видалили, ліміт читача і тд)
// тому перед відкатом все перевіряємо
// операція зі стеку знімається в будь-якому разі, навіть якщо відкат не вдався
void undoLastOperation(BookArray& books, LoanNode*& loansHead, OpNode*& undoOp) {
    if (undoOp == nullptr) {
        cout << "Немає операцій для скасування!" << endl;
        return;
    }

    OpNode* op = undoOp;
    undoOp = op->next;
    int index = findBookIndexById(books, op->bookId);

    if (index == -1) {
        cout << "Неможливо скасувати: книгу вже видалено.\n";
    } else if (op->type == OperationType::ISSUE) {
        if (removeLoan(loansHead, op->bookId, op->readerName, op->issueDay)) {
            books.data[index].availableCopies++;
            books.data[index].borrowCount--;
            cout << "Скасовано операцію " << op->type << " (книга " << op->bookId << ", читач " << op->readerName << ").\n";
        } else {
            cout << "Неможливо скасувати: позичку не знайдено.\n";
        }
    } else {
        if (books.data[index].availableCopies <= 0) {
            cout << "Неможливо скасувати: немає вільних примірників.\n";
        } else if (countReaderLoans(loansHead, op->readerName) >= MAX_BOOKS_PER_READER) {
            cout << "Неможливо скасувати: у читача " << op->readerName << " вже є " << MAX_BOOKS_PER_READER << " книги.\n";
        } else {
            addLoan(loansHead, op->bookId, op->readerName, op->issueDay);
            books.data[index].availableCopies--;
            cout << "Скасовано операцію " << op->type << " (книга " << op->bookId << ", читач " << op->readerName << ").\n";
        }
    }

    delete op;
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

// видача без перевірок, тільки для тестових даних
// (теж йде в стек undo, тому на демо можна одразу скасувати)
void seedIssue(BookArray& books, LoanNode*& head, OpNode*& undoOp, int id, const string& reader, int day) {
    int index = findBookIndexById(books, id);
    books.data[index].availableCopies--;
    books.data[index].borrowCount++;
    addLoan(head, id, reader, day);
    pushOp(undoOp, OperationType::ISSUE, id, reader, day, day);
}

// Ann взяла 2 книги в день 1 -> після дня 15 вже боржник, зручно показувати пункт 6
void loadTestData(BookArray& books, LoanNode*& head, OpNode*& undoOp) {
    Book b1;
    b1.id = 1;
    b1.title = "Kobzar";
    b1.author = "Shevchenko";
    b1.year = 1840;
    b1.totalCopies = 2;
    b1.availableCopies = 2;
    b1.borrowCount = 0;
    pushBook(books, b1);

    Book b2;
    b2.id = 2;
    b2.title = "Clean Code";
    b2.author = "Martin";
    b2.year = 2008;
    b2.totalCopies = 1;
    b2.availableCopies = 1;
    b2.borrowCount = 0;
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

    while (running) {
        printf("\n       ___               _(_)_ \n");
        printf("      | ~ |   ___       (_)@(_)\n");
        printf("      | ~ |  | ~ |  ___   /(_) \n");
        printf("      |   |  | ~ | | ~ |  \\|/  \n");
        printf("      |___|  |___| |___| [___] \n");
        printf("    ===========================\n");
        printf("+---------- Dorm Library ----------+\n");
        printf("| %-43s |\n", "1. Додати книгу");
        printf("| %-48s |\n", "2. Показати всі книги");
        printf("| %-43s |\n", "3. Знайти книгу");
        printf("| %-43s |\n", "4. Видати книгу");
        printf("| %-45s |\n", "5. Прийняти книгу");
        printf("| %-46s |\n", "6. Боржники на день");
        printf("| %-51s |\n", "7. Найпопулярніша книга");
        printf("| %-48s |\n", "8. Сортувати за роком");
        printf("| %-45s |\n", "9. Видалити книгу");
        printf("| %-56s |\n", "10. Скасувати останню операцію");
        printf("| %-37s |\n", "0. Вихід");
        printf("+----------------------------------+\n");

        int choice = readInt("Оберіть пункт меню: ");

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

            int sortChoice = readInt("> Оберіть напрямок сортування: ");
            bool sortBool = true;

            if (sortChoice == 1) {
                sortBool = true;
            } else if (sortChoice == 2) {
                sortBool = false;
            } else {
                printf("\n  [ ! ] Невірний вибір. Сортування скасовано.\n\n");
                break;
            }

            sortByYear(books, sortBool);
            break;
        }
        case 9:
            printDeleteBookHeader();
            deleteBook(books);
            break;
        case 10:
            printUndoHeader();
            undoLastOperation(books, loansHead, undoTop);
            break;
        default:
            cout << "Невідомий пункт меню. Спробуйте ще раз.\n";
        }
    }

    // чистимо всю динамічну пам'ять перед виходом
    freeLoans(loansHead);
    freeBookArray(books);
    freeOps(undoTop);

    cout << "Пам'ять звільнено. До побачення!\n";
    return 0;
}