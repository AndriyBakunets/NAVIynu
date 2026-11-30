#include <iostream>
#include <limits>
#include <string>
#include <cctype>
using namespace std;


// ============================================================
// 1. ОСНОВНІ ТИПИ ДАНИХ (enum, struct, operator<<)
// ============================================================

// Статус операції для майбутнього стеку скасування (Undo)
const int LOAN_DAYS = 14;
const int FINE_PER_DAY = 2;

enum class OperationType {
    ISSUE,  // ВИДАЧА
    RETURN  // ПОВЕРНЕННЯ
};

ostream& operator<<(ostream& os, OperationType type) {
    return os << (type == OperationType::ISSUE ? "ВИДАЧА" : "ПОВЕРНЕННЯ");
}

// Структура книги
struct Book {
    int id;
    string title;
    string author;
    int year;
    int totalCopies;
    int availableCopies;
    int borrowCount; // скільки разів книгу видавали за весь час (для "Найпопулярнішої")
};

// Перевантаження оператора << для зручного виводу книги через cout << book
ostream& operator<<(ostream& os, const Book& book) {
    os << "[" << book.id << "] "
        << book.title << " | "
        << book.author << " | "
        << book.year << " | "
        << "вільних: " << book.availableCopies << "/" << book.totalCopies
        << " (видач: " << book.borrowCount << ")";
    return os;
}

//Допоміжна функція для переводу тексту в нижній регістр, бо toLower змінює 1 char
string toLower(string str) {
    for (size_t i = 0; i < str.length(); i++)
    {
        str[i] = static_cast<char>(tolower(static_cast<unsigned char>(str[i])));
    }
    return str;
}

// ============================================================
// 2. ДИНАМІЧНИЙ МАСИВ КНИГ
// ============================================================

struct BookArray {
    Book* data;
    int size;
    int capacity;
};

// Ініціалізація порожнього динамічного масиву
void initBookArray(BookArray& arr) {
    arr.capacity = 4;
    arr.size = 0;
    arr.data = new Book[arr.capacity];
}

// Звільнення пам'яті динамічного масиву
void freeBookArray(BookArray& arr) {
    delete[] arr.data;
    arr.data = nullptr;
    arr.size = 0;
    arr.capacity = 0;
}

// Додавання книги в кінець масиву (з подвоєнням ємності при потребі)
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
void removeBookAt(BookArray& arr, int index){
    arr.size--;
    for (int i = index; i < arr.size; i++) {
        arr.data[i] = arr.data[i + 1];
    }
}

// Пошук індексу книги за id (повертає -1, якщо не знайдено)
int findBookIndexById(const BookArray& arr, int id) {
    for (int i = 0; i < arr.size; i++) {
        if (arr.data[i].id == id) {
            return i;
        }
    }
    return -1;
}

// ============================================================
// 3. ОДНОЗВ'ЯЗНИЙ СПИСОК ПОЗИЧОК
// ============================================================

struct LoanNode {
    int bookId;
    string readerName;
    int issueDay;
    LoanNode* next;
};

// Додати нову позичку на початок списку
void addLoan(LoanNode*& head, int bookId, const string& readerName, int issueDay) {
    LoanNode* newNode = new LoanNode;
    newNode->bookId = bookId;
    newNode->readerName = readerName;
    newNode->issueDay = issueDay;
    newNode->next = head;

    head = newNode;
}

// Порахувати, скільки книг зараз на руках у конкретного читача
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

// Звільнити всю пам'ять списку позичок
void freeLoans(LoanNode*& head) {
    while (head != nullptr) {
        LoanNode* toDelete = head;
        head = head->next;
        delete toDelete;
    }
}

LoanNode* findLoan(LoanNode* head, int bookId, const string& reader) {

    for (LoanNode* cur = head; cur != nullptr; cur = cur->next) {
        if (cur->bookId == bookId && ((toLower(cur->readerName) == toLower(reader)))) { return cur; }
    }
    return nullptr;
}
bool removeLoan(LoanNode*& head, int bookId, const string& reader, int issueDay) {
    LoanNode* prev = nullptr;
    LoanNode* cur = head;
    while (cur != nullptr) {
        if (cur->bookId == bookId && cur->issueDay == issueDay && (toLower(cur->readerName) == toLower(reader))) {
            if (prev) {
               prev->next = cur->next;
            }
            else { head = cur->next; }
            delete cur;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

// ============================================================
// 4. ДОПОМІЖНІ ФУНКЦІЇ БЕЗПЕЧНОГО ВВОДУ
// ============================================================

// Безпечне зчитування цілого числа (не ламається від тексту)
int readInt(const string& prompt) {
    int value = 0;
    while (true) {
        cout << prompt;
        if (cin >> value && cin.peek() == '\n') {
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); //numeric_limits<streamsize>::max() це тіпа те соме що ми писали 10000, '\n' але більш безпечний варіант
            return value;
        }
        if (cin.eof()) {                 // Ctrl+Z / Ctrl+D: інакше цикл без кінця
            cout << "\nВвід завершено.\n";
            return 0;
        }
        cout << "Помилка вводу. Будь ласка, введіть ціле число.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

bool isBlank(const string& s) { return s.find_first_not_of(" \t\r") == string::npos; }

bool isLatinText(const string& s) {
    for (size_t i = 0; i < s.length(); i++)
    {
        if (s[i] < 32 || s[i] > 126) {
            return false;
        }
    }
    return true;
}
bool isValidName(const string& s) {
    bool hasLetter = false;
    for (size_t i = 0; i < s.length(); i++) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (isalpha(c)) {
            hasLetter = true;
        } else if (c != ' ' && c != '-' && c != '\'') {
            return false;
        }
    }
    return hasLetter;
}

// Безпечне зчитування непорожнього рядка
string readLine(const string& prompt, bool nameOnly = false) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) return "";           // кінець вводу (Ctrl+Z / Ctrl+D)
        if (isBlank(line)) { cout << "Поле не може бути порожнім.\n"; continue; }

        // Обрізаємо випадкові пробіли на початку і в кінці рядка
        size_t start = line.find_first_not_of(" \t\r");
        size_t end = line.find_last_not_of(" \t\r");
        line = line.substr(start, end - start + 1);

        if (!isLatinText(line)) { cout << "Дозволена лише латиниця.\n"; continue; }
        if (nameOnly && !isValidName(line)) {
            cout << "Ім'я: лише літери, пробіл, '-' та апостроф.\n";
            continue;
        }
        return line;
    }
}

//Порахувати кількість прострочених днів
int calcOverdue(int issueDay, int currentDay) {
    int overdue = currentDay - (issueDay + LOAN_DAYS);
    return overdue > 0 ? overdue : 0;
}
//Прострочені дні у грн
int calcFine(int issueDay, int currentDay) {
    return calcOverdue(issueDay, currentDay) * FINE_PER_DAY;
}

int totalFine(const LoanNode* node, int day) {          // рекурсивна сума по списку
    if (node == nullptr) return 0;
    return calcFine(node->issueDay, day) + totalFine(node->next, day);
}

//Структура операції для пункту віміни
struct OpNode {
    OperationType type;
    int bookId;
    string readerName;
    int issueDay;
    int opDay;
    OpNode* next;
};

void pushOp(OpNode*& top, OperationType type, int bookId, const string& reader, int issueDay, int opDay) {
    top = new OpNode{ type, bookId, reader, issueDay, opDay, top };
}
void freeOps(OpNode*& top) {
    while (top != nullptr) { 
        OpNode* t = top; 
        top = top->next;
        delete t; 
    }
}

// ============================================================
// 5. ОСНОВНІ ФУНКЦІЇ: ДОДАВАННЯ І ВИДАЧА КНИГ
// ============================================================

// Пункт меню 1: Додати книгу
void addBook(BookArray& books) {
    int id = readInt("Введіть ID книги (додатне ціле число): ");
    if (id <= 0) {
        cout << "Помилка: ID має бути більшим за 0.\n";
        return;
    }
    if (findBookIndexById(books, id) != -1) {
        cout << "Помилка: книга з ID " << id << " вже існує.\n";
        return;
    }

    string title = readLine("Введіть назву книги (латиницею): ");
    if (title.empty()) {
        return;
    }
    string author = readLine("Введіть автора (латиницею): ", true);
    if (author.empty()) {
        return;
    }
    int year = readInt("Введіть рік видання: ");
    if (year <= 0) {
        cout << "Помилка: рік має бути додатним.\n";
        return;
    }

    int totalCopies = readInt("Введіть кількість примірників: ");
    if (totalCopies <= 0) {
        cout << "Помилка: кількість примірників має бути не менше 1.\n";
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
    cout << "Книгу успішно додано: " << newBook << "\n";
}

// Пункт меню 2: Показати всі книги
void showAllBooks(const BookArray& books) {
    if (books.size == 0) {
        cout << "У бібліотеці поки немає книг.\n";
        return;
    }
    for (int i = 0; i < books.size; i++) {
        cout << books.data[i] << "\n";
    }
}

// Пункт меню 4: Видати книгу читачеві
void issueBook(BookArray& books, LoanNode*& loansHead, OpNode*& undoOp) {
    const int MAX_BOOKS_PER_READER = 3;

    int id = readInt("Введіть ID книги для видачі: ");
    int index = findBookIndexById(books, id);
    if (index == -1) {
        cout << "Помилка: книгу з ID " << id << " не знайдено.\n";
        return;
    }

    if (books.data[index].availableCopies <= 0) {
        cout << "Відмова: немає вільних примірників книги \"" << books.data[index].title << "\".\n";
        return;
    }

    string readerName = readLine("Введіть ім'я читача (латиницею): ", true);
    if (readerName.empty()) {
        return;
    }
    if (countReaderLoans(loansHead, readerName) >= MAX_BOOKS_PER_READER) {
        cout << "Відмова: у читача " << readerName << " вже є " << MAX_BOOKS_PER_READER << " книги.\n";
        return;
    }

    int day = readInt("Введіть день видачі (додатне ціле число): ");
    if (day <= 0) {
        cout << "Помилка: день має бути більшим за 0.\n";
        return;
    }

    // Оновлюємо дані книги та додаємо позичку в список
    books.data[index].availableCopies--;
    books.data[index].borrowCount++;
    addLoan(loansHead, id, readerName, day);
    pushOp(undoOp, OperationType::ISSUE, id, readerName, day, day);

    cout << "Видано \"" << books.data[index].title << "\" читачеві " << readerName
        << " у день " << day << ". Залишилось вільних: "
        << books.data[index].availableCopies << "/" << books.data[index].totalCopies << "\n";
}



void findByName(const BookArray& books) {
    string query;

    //Зчитуємо весь рядок з пробілами якщо юзер введе James Clear
    query = readLine("Введіть назву книги або автора: ");
    if (query.empty()) {
        return;
    }
    query = toLower(query);

    int found = 0;
    for (int i = 0; i < books.size; i++)
    {
        string lowerTitle = toLower(books.data[i].title);
        string lowerAuthor = toLower(books.data[i].author);

        if (lowerTitle.find(query) != string::npos || lowerAuthor.find(query) != string::npos)
        {
            cout << "Знайдено: " << books.data[i] << "\n";
            found++;
        }
    }
    if (found==0) {
        cout << "Книг або авторів за запитом '" << query << "' не знайдено!" << endl;
    }
}

void recieveBook(BookArray& books, LoanNode*& head, OpNode*& undoOp){

    int id = readInt("Введіть ID книги: ");
    int index = findBookIndexById(books, id);
    if (index == -1) { 
        cout << "Помилка: книгу з ID " << id << " не знайдено.\n"; 
        return; 
    }
    //add валідація на ім'я
    string readerName = readLine("Введіть ім'я читача (латиницею): ",true);
    if (readerName.empty()) {
        return;
    }

    int day = readInt("Введіть день повернення (додатне ціле число): ");
    if (day <= 0) { 
        cout << "Помилка: день має бути більшим за 0.\n";
        return; 
    }

    LoanNode* loan = findLoan(head, id, readerName);
    if (loan == nullptr) { 
        cout << "Помилка: у читача " << readerName << " немає цієї книги." << endl; 
        return;
    }
    if (day < loan->issueDay) { 
        cout << "Помилка: день повернення раніше за день видачі." << endl;
        return;
    }

    int issueDay = loan->issueDay;
    string realName = loan->readerName;
    int overdue = calcOverdue(issueDay, day);
    int fine = calcFine(issueDay, day);

    removeLoan(head, id, realName, issueDay);
    pushOp(undoOp, OperationType::RETURN, id, realName, issueDay, day);

    books.data[index].availableCopies++;

    cout << "Книгу \"" << books.data[index].title << "\" повернено. Прострочення: " << overdue << " дн. Штраф: " << fine << " грн\n";
}



void debtorsOnDay(const BookArray& books, LoanNode*& head){
    int day = readInt("Введіть день перевірки: ");
    if (day <= 0) { 
        cout << "Помилка: день має бути більшим за 0." << endl;
        return; 
    }
    bool any = false;
    
    for (LoanNode* cur = head; cur != nullptr; cur = cur->next) {
        int overdue = calcOverdue(cur->issueDay, day);
        if (overdue > 0) {
            any = true;
            int index = findBookIndexById(books, cur->bookId);
            cout << cur->readerName << ": " << (index != -1 ? books.data[index].title : "?") << " " << overdue << " дн. (" << overdue * FINE_PER_DAY << " грн)\n";
        }
    }
    if (!any) cout << "Боржників немає.\n";
    else cout << "Разом: " << totalFine(head, day) << " грн\n";
}

//Рахує по проперті яке Саня створив
void bestSeller(const BookArray& books) {
    int maxCount = 0;
    for (int i = 0; i < books.size; i++) {
        if (books.data[i].borrowCount > maxCount) {
            maxCount = books.data[i].borrowCount;
        }
    }

    if (maxCount == 0) { 
        cout << "Видач ще не було." << endl; 
        return; 
    }

    for (int i = 0; i < books.size; i++) {
        if (books.data[i].borrowCount == maxCount) {
            cout << books.data[i].title << " (" << maxCount << " видач)\n";
        }
    }
            
}

void sortByYear(BookArray& books, bool asc = true){

    if (books.size == 0) {
        cout << "Список книг порожній." << endl;
        return;
    }

    for (int i = 0; i < books.size-1; i++)
    {
        int targetIndex = i;
        for (int j = i+1; j < books.size; j++)
        {
            bool condition = asc ? (books.data[j].year < books.data[targetIndex].year) : (books.data[j].year > books.data[targetIndex].year);

            if (condition) {
                targetIndex = j;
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

void deleteBook(BookArray& books){
    int id = readInt("Введіть ID книги для видалення: ");
    int index = findBookIndexById(books, id);
    if (index == -1) {
        cout << "Книгу з таким ID не знайдено!" << endl;
        return;
    }
    if (books.data[index].availableCopies != books.data[index].totalCopies) {
        cout << "Заборонено, хоч один примірник у читача" << endl;
        return;
    }
    string title = books.data[index].title;
    removeBookAt(books, index);
    cout << "Книга: " << title << " була видалена" << endl;
}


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
    }
    else if (op->type == OperationType::ISSUE) {
        if (removeLoan(loansHead, op->bookId, op->readerName, op->issueDay)) {
            books.data[index].availableCopies++;
            books.data[index].borrowCount--;
            cout << "Скасовано операцію " << op->type << " (книга " << op->bookId << ", читач " << op->readerName << ").\n";
        }
        else {
            cout << "Неможливо скасувати: позичку не знайдено.\n";
        }
    }
    else {
        if (books.data[index].availableCopies <= 0) {
            cout << "Неможливо скасувати: немає вільних примірників.\n";
        }
        else if (countReaderLoans(loansHead, op->readerName) >= 3) {
            cout << "Неможливо скасувати: у читача " << op->readerName << " вже є 3 книги.\n";
        }
        else {
            addLoan(loansHead, op->bookId, op->readerName, op->issueDay);
            books.data[index].availableCopies--;
            cout << "Скасовано операцію " << op->type << " (книга " << op->bookId << ", читач " << op->readerName << ").\n";
        }
    }
    delete op;
}


//AI USECASE щось типу сідера
// Видача без вводу: оновлює книгу, список позичок і стек undo
void seedIssue(BookArray& books, LoanNode*& head, OpNode*& undoOp, int id, const string& reader, int day) {
    int index = findBookIndexById(books, id);
    books.data[index].availableCopies--;
    books.data[index].borrowCount++;
    addLoan(head, id, reader, day);
    pushOp(undoOp, OperationType::ISSUE, id, reader, day, day);
}

void loadTestData(BookArray& books, LoanNode*& head, OpNode*& undoOp) {
    pushBook(books, Book{ 1, "Kobzar", "Shevchenko", 1840, 2, 2, 0 });
    pushBook(books, Book{ 2, "Clean Code", "Martin", 2008, 1, 1, 0 });
    seedIssue(books, head, undoOp, 1, "Ann", 1);
    seedIssue(books, head, undoOp, 2, "Ann", 1);
    seedIssue(books, head, undoOp, 1, "Bob", 3);
    cout << "Тестові дані завантажено: книги 1, 2; читачі Ann, Bob.\n";
}


// 6. ТЕСТОВИЙ MAIN


int main() {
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
        cout << "\n=== Dorm Library ===\n";
        cout << "1. Додати книгу\n";
        cout << "2. Показати всі книги\n";
        cout << "3. Знайти книгу\n";
        cout << "4. Видати книгу\n";
        cout << "5. Прийняти книгу\n";
        cout << "6. Боржники на день\n";
        cout << "7. Найпопулярніша книга\n";
        cout << "8. Сортувати за роком\n";
        cout << "9. Видалити книгу\n";
        cout << "10. Скасувати останню операцію\n";
        cout << "0. Вихід\n";

        int choice = readInt("Оберіть пункт меню: ");

        switch (choice) {
        case 0:
            cout << "Вихід з програми...\n";
            running = false;
            break;
        case 1:
            addBook(books);
            break;
        case 2:
            showAllBooks(books);
            break;
        case 3:
            findByName(books);
            break;
        case 4:
            issueBook(books, loansHead, undoTop);
            break;
        case 5:
            recieveBook(books,loansHead, undoTop);
            break;
        case 6:
            debtorsOnDay(books,loansHead);
            break;
        case 7:
            bestSeller(books);
            break;
        case 8: {
            int sortChoice = readInt("1 - Сортувати за зростанням\n2 - Сортувати за Спаданням\nВаш вибір: ");
            bool sortBool = true;

            if (sortChoice == 1) { sortBool = true; }
            else if (sortChoice == 2) { sortBool = false; }
            else {
                cout << "Невірний вибір.\n";
                break;
            }
        
            sortByYear(books, sortBool);
            break;
        }
        case 9:
            deleteBook(books);
            break;
        case 10:
            undoLastOperation(books,loansHead,undoTop);
            break;
        default:
            cout << "Невідомий пункт меню. Спробуйте ще раз.\n";
        }
    }

    // Обов'язкове звільнення всієї динамічної пам'яті при виході
    freeLoans(loansHead);
    freeBookArray(books);
    freeOps(undoTop);

    cout << "Пам'ять звільнено. До побачення!\n";
    return 0;
}
