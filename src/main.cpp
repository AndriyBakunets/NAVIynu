#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>

#ifdef _WIN32
#include <windows.h>
#endif

static const char* CLR_RESET  = "\033[0m";
static const char* CLR_GRAY   = "\033[90m";
static const char* CLR_RED    = "\033[91m";
static const char* CLR_GREEN  = "\033[92m";
static const char* CLR_YELLOW = "\033[93m";
static const char* CLR_CYAN   = "\033[96m";

#define LANG_UA 0
#define LANG_EN 1
static int g_lang = LANG_UA;

static const char* T(const char* ua, const char* en) {
    if (g_lang == LANG_EN) {
        return en;
    } else {
        return ua;
    }
}

#define LOAN_DAYS            14
#define FINE_PER_DAY         2
#define MAX_BOOKS_PER_READER 3

#define MIN_ID         1
#define MAX_ID         999999
#define MIN_YEAR       1450
#define CURRENT_YEAR   2026
#define MAX_COPIES     1000
#define MAX_BOOKS      10000
#define MAX_TITLE_LEN  60
#define MAX_AUTHOR_LEN 40
#define MAX_READER_LEN 30
#define MIN_DAY        1
#define MAX_DAY        100000
#define MENU_MIN       0
#define MENU_MAX       11
#define DESC_MAX_CHARS 200
#define DESC_BUF       512
#define TEXT_BUF       512
#define LINE_LEN       256
#define DESC_WRAP      60
#define CARD_MAX_LINES 16
#define SHELF_PER_ROW  8

#define W_ID     7
#define W_TITLE  24
#define W_AUTHOR 18
#define W_YEAR   4
#define W_FREE   9
#define W_CNT    6

#define MENU_COL   30
#define KV_LABEL_W 12

typedef enum { OP_ISSUE, OP_RETURN } OpType;
typedef enum { TK_FREE, TK_TITLE, TK_NAME } TextKind;

typedef struct {
    int id;
    char title[MAX_TITLE_LEN + 1];
    char author[MAX_AUTHOR_LEN + 1];
    int year;
    int totalCopies;
    int availableCopies;
    int borrowCount;
    char descUA[DESC_BUF];
    char descEN[DESC_BUF];
} Book;

typedef struct {
    Book* data;
    int size;
    int capacity;
} BookArray;

/* Нові позички додаються на початок списку */
typedef struct LoanNode {
    int bookId;
    char reader[MAX_READER_LEN + 1];
    int issueDay;
    struct LoanNode* next;
} LoanNode;

typedef struct OpNode {
    OpType type;
    int bookId;
    char reader[MAX_READER_LEN + 1];
    int issueDay;
    struct OpNode* next;
} OpNode;

typedef struct {
    char lines[CARD_MAX_LINES][TEXT_BUF];
    int count;
} Card;

static BookArray g_books;
static LoanNode* g_loans = NULL;
static OpNode*   g_undo  = NULL;

static int uchar(char c) {
    return (unsigned char)c;
}

/* Байти продовження UTF-8 (10xxxxxx) не рахуються як окремі символи */
static int displayWidth(const char* s) {
    int w = 0;
    for (const char* p = s; *p; p++) {
        if ((uchar(*p) & 0xC0) != 0x80) {
            w++;
        }
    }
    return w;
}

static void repeatChar(char c, int n) {
    for (int i = 0; i < n; i++) {
        putchar(c);
    }
}

static void printFit(const char* s, int width) {
    int dw = displayWidth(s);
    if (dw <= width) {
        printf("%s", s);
        repeatChar(' ', width - dw);
        return;
    }
    int w = 0;
    for (const char* p = s; *p; p++) {
        bool lead = (uchar(*p) & 0xC0) != 0x80;
        if (lead && w >= width - 2) {
            break;
        }
        if (lead) {
            w++;
        }
        putchar(*p);
    }
    printf("..");
    repeatChar(' ', width - (w + 2));
}

static bool equalsCI(const char* a, const char* b) {
    while (*a && *b) {
        if (tolower(uchar(*a)) != tolower(uchar(*b))) {
            return false;
        }
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static bool containsCI(const char* hay, const char* needle) {
    size_t nl = strlen(needle);
    if (nl == 0) {
        return true;
    }
    for (size_t i = 0; hay[i]; i++) {
        size_t k = 0;
        while (k < nl && hay[i + k] &&
               tolower(uchar(hay[i + k])) == tolower(uchar(needle[k]))) {
            k++;
        }
        if (k == nl) {
            return true;
        }
    }
    return false;
}

static void trimInPlace(char* s) {
    size_t n = strlen(s);
    size_t b = 0;
    while (b < n && isspace(uchar(s[b]))) {
        b++;
    }
    size_t e = n;
    while (e > b && isspace(uchar(s[e - 1]))) {
        e--;
    }
    memmove(s, s + b, e - b);
    s[e - b] = '\0';
}

static void collapseSpaces(char* s) {
    int j = 0;
    bool prevSpace = false;
    for (int i = 0; s[i]; i++) {
        if (s[i] == ' ' && prevSpace) {
            continue;
        }
        prevSpace = (s[i] == ' ');
        s[j++] = s[i];
    }
    s[j] = '\0';
}

static void printError(const char* msg) {
    printf("\n  %s[ ! ] %s%s\n\n", CLR_RED, msg, CLR_RESET);
}

static void printOk(const char* msg) {
    printf("\n  %s[ OK ] %s%s\n\n", CLR_GREEN, msg, CLR_RESET);
}

static void cardInit(Card* c) {
    c->count = 0;
}

static void cardAdd(Card* c, const char* text) {
    if (c->count < CARD_MAX_LINES) {
        snprintf(c->lines[c->count], TEXT_BUF, "%s", text);
        c->count++;
    }
}

static void cardKv(Card* c, const char* label, const char* value) {
    char buf[TEXT_BUF];
    int pad = KV_LABEL_W - displayWidth(label);
    if (pad < 0) {
        pad = 0;
    }
    snprintf(buf, sizeof buf, "%s%*s: %s", label, pad, "", value);
    cardAdd(c, buf);
}

static void cardKvf(Card* c, const char* label, const char* fmt, ...) {
    char val[TEXT_BUF];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(val, sizeof val, fmt, ap);
    va_end(ap);
    cardKv(c, label, val);
}

static void cardAddWrapped(Card* c, const char* text, int width) {
    char line[TEXT_BUF] = "";
    int lw = 0;
    const char* p = text;
    while (*p) {
        const char* ws = p;
        while (*p && *p != ' ') {
            p++;
        }
        char word[TEXT_BUF];
        size_t wl = (size_t)(p - ws);
        if (wl >= sizeof word) {
            wl = sizeof word - 1;
        }
        memcpy(word, ws, wl);
        word[wl] = '\0';
        int ww = displayWidth(word);

        int extra = (lw > 0) ? 1 : 0;
        if (lw > 0 && lw + extra + ww > width) {
            cardAdd(c, line);
            line[0] = '\0';
            lw = 0;
            extra = 0;
        }
        if (extra) {
            strcat(line, " ");
            lw++;
        }
        strcat(line, word);
        lw += ww;

        while (*p == ' ') {
            p++;
        }
    }
    if (lw > 0) {
        cardAdd(c, line);
    }
}

static void cardAddDescription(Card* c, const char* label, const char* text) {
    if (text[0] == '\0') {
        cardKv(c, label, T("(немає опису)", "(no description)"));
        return;
    }
    Card tmp;
    cardInit(&tmp);
    cardAddWrapped(&tmp, text, DESC_WRAP);
    for (int i = 0; i < tmp.count; i++) {
        if (i == 0) {
            cardKv(c, label, tmp.lines[i]);
        } else {
            char buf[TEXT_BUF];
            snprintf(buf, sizeof buf, "%*s%s", KV_LABEL_W + 2, "", tmp.lines[i]);
            cardAdd(c, buf);
        }
    }
}

static void printCard(const char* color, const char* title, const Card* c) {
    int textW = 40;
    if (displayWidth(title) + 4 > textW) {
        textW = displayWidth(title) + 4;
    }
    for (int i = 0; i < c->count; i++) {
        int w = displayWidth(c->lines[i]);
        if (w > textW) {
            textW = w;
        }
    }

    int fill = textW + 2;
    int tl = displayWidth(title) + 2;
    int left = (fill - tl) / 2;
    int right = fill - tl - left;

    printf("\n  %s+", color);
    repeatChar('-', left);
    printf(" %s ", title);
    repeatChar('-', right);
    printf("+\n");

    for (int i = 0; i < c->count; i++) {
        printf("  | ");
        printFit(c->lines[i], textW);
        printf(" |\n");
    }

    printf("  +");
    repeatChar('-', fill);
    printf("+%s\n\n", CLR_RESET);
}

static const int TBL_W[6] = { W_ID, W_TITLE, W_AUTHOR, W_YEAR, W_FREE, W_CNT };

static void printSepLine(const int* w, int n) {
    printf("  +");
    for (int i = 0; i < n; i++) {
        repeatChar('-', w[i] + 2);
        printf("+");
    }
    printf("\n");
}

static void printRowCells(const int* w, const char* const* cells, int n) {
    printf("  |");
    for (int i = 0; i < n; i++) {
        printf(" ");
        printFit(cells[i], w[i]);
        printf(" |");
    }
    printf("\n");
}

static bool bookVisible(const Book* b, const char* query, bool onlyAvail) {
    if (onlyAvail && b->availableCopies <= 0) {
        return false;
    }
    if (query == NULL) {
        return true;
    }
    return containsCI(b->title, query) || containsCI(b->author, query);
}

static int countVisible(const char* query, bool onlyAvail) {
    int n = 0;
    for (int i = 0; i < g_books.size; i++) {
        if (bookVisible(&g_books.data[i], query, onlyAvail)) {
            n++;
        }
    }
    return n;
}

static void printBooksTable(const char* query, bool onlyAvail) {
    const char* head[6] = {
        "ID", T("Назва", "Title"), T("Автор", "Author"), T("Рік", "Year"),
        T("Вільних", "Available"), T("Видач", "Loans")
    };
    printSepLine(TBL_W, 6);
    printRowCells(TBL_W, head, 6);
    printSepLine(TBL_W, 6);

    for (int i = 0; i < g_books.size; i++) {
        const Book* b = &g_books.data[i];
        if (!bookVisible(b, query, onlyAvail)) {
            continue;
        }
        char idb[16], yb[16], fb[16], cb[16];
        snprintf(idb, sizeof idb, "#%d", b->id);
        snprintf(yb, sizeof yb, "%d", b->year);
        snprintf(fb, sizeof fb, "%d/%d", b->availableCopies, b->totalCopies);
        snprintf(cb, sizeof cb, "%d", b->borrowCount);
        const char* cells[6] = { idb, b->title, b->author, yb, fb, cb };
        printRowCells(TBL_W, cells, 6);
    }
    printSepLine(TBL_W, 6);
}

/* Полиця: корінець на кожну книгу, колір показує наявність */
static void printShelf(void) {
    printf("\n  ");
    for (int i = 0; i < g_books.size; i++) {
        const Book* b = &g_books.data[i];
        const char* color;
        if (b->availableCopies == b->totalCopies) {
            color = CLR_GREEN;
        } else if (b->availableCopies > 0) {
            color = CLR_YELLOW;
        } else {
            color = CLR_RED;
        }
        printf("%s[%-6.6s]%s ", color, b->title, CLR_RESET);
        if ((i + 1) % SHELF_PER_ROW == 0 && i + 1 < g_books.size) {
            printf("\n  ");
        }
    }

    int shown = g_books.size;
    if (shown > SHELF_PER_ROW) {
        shown = SHELF_PER_ROW;
    }
    printf("\n  %s", CLR_GRAY);
    repeatChar('=', shown * 9);
    printf("%s\n", CLR_RESET);

    printf("  %s[ ]%s %s   %s[ ]%s %s   %s[ ]%s %s\n",
           CLR_GREEN, CLR_RESET, T("всі вдома", "all in"),
           CLR_YELLOW, CLR_RESET, T("частково", "partly out"),
           CLR_RED, CLR_RESET, T("всі на руках", "all out"));
}

static void printSplashScreen(void) {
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

static void menuRow(const char* l, const char* lc, const char* r, const char* rc) {
    printf("%s  ||||  %s", CLR_GRAY, CLR_RESET);
    printf("%s", lc);
    printFit(l, MENU_COL);
    printf("%s", CLR_RESET);
    printf("%s  |  %s", CLR_GRAY, CLR_RESET);
    printf("%s", rc);
    printFit(r, MENU_COL);
    printf("%s", CLR_RESET);
    printf("%s  ||||%s\n", CLR_GRAY, CLR_RESET);
}

static void printMainMenu(void) {
    printf("\n");

    printf("%s", CLR_GRAY);
    repeatChar(' ', 6);
    repeatChar('_', 32);
    repeatChar(' ', 3);
    repeatChar('_', 32);
    printf("%s\n", CLR_RESET);

    printf("%s  .-/|", CLR_GRAY);
    repeatChar(' ', 32);
    printf("\\ /");
    repeatChar(' ', 33);
    printf("|\\-.%s\n", CLR_RESET);

    menuRow(T("[ КАТАЛОГ ]", "[ CATALOG ]"), CLR_YELLOW,
            T("[ АБОНЕМЕНТ ]", "[ LOANS ]"), CLR_YELLOW);
    menuRow(T("1. Додати книгу", "1. Add book"), "",
            T("4. Видати книгу", "4. Issue book"), "");
    menuRow(T("2. Всі книги", "2. All books"), "",
            T("5. Прийняти книгу", "5. Return book"), "");
    menuRow(T("3. Знайти книгу", "3. Find book"), "",
            T("6. Боржники на день", "6. Debtors on day"), "");
    menuRow(T("11. Доступні книги", "11. Available books"), "", "", "");
    menuRow(T("[ КЕРУВАННЯ ]", "[ MANAGE ]"), CLR_YELLOW,
            T("[ РЕЙТИНГ / ДІЇ ]", "[ RATINGS / ACTIONS ]"), CLR_YELLOW);
    menuRow(T("8. Сортувати за роком", "8. Sort by year"), "",
            T("7. Бестселер", "7. Bestseller"), "");
    menuRow(T("9. Видалити книгу", "9. Delete book"), CLR_RED,
            T("10. Скасувати дію", "10. Undo action"), "");
    menuRow(T("0. Вихід", "0. Exit"), CLR_RED, "", "");

    printf("%s  ||||", CLR_GRAY);
    repeatChar('_', 34);
    printf("V");
    repeatChar('_', 34);
    printf("||||%s\n", CLR_RESET);

    printf("%s  ||/", CLR_GRAY);
    repeatChar('=', 34);
    printf("/ \\");
    repeatChar('=', 31);
    printf("\\||||%s\n", CLR_RESET);

    printf("%s  '", CLR_GRAY);
    repeatChar('-', 35);
    printf("~___~");
    repeatChar('-', 34);
    printf("-'%s\n", CLR_RESET);
}

static void printAddBookHeader(void) {
    printf("\n");
    printf("               %s*%s        .---------.      %s.   *%s\n", CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET);
    printf("          %s.%s            /         /|      %s_%s\n", CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET);
    printf("                      +---------+ |    %s_| |_%s   %s*%s\n", CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET);
    printf("               %s+%s      |  ~~~~~  | |   %s|_   _|%s\n", CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET);
    printf("          %s*%s           |  ~~~~~  | |     %s|_|%s  %s.%s\n", CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET);
    printf("                      |         |/\n");
    printf("             =========+=========+=========\n");
    printf("                 ===[ %s ]===\n\n", T("Додавання книги", "Add book"));
}

static void printAllBooksHeader(void) {
    char badge[64];
    snprintf(badge, sizeof badge, T("%d книг(и)", "%d book(s)"), g_books.size);

    printf("\n\n");
    printf("                               _____   _____   _____      .-----------.\n");
    printf("                              /    /| /    /| /    /|    /  %s%s%s |\n",
           CLR_YELLOW, T("У ФОНДІ:", "IN STOCK:"), CLR_RESET);
    printf("                             +----+ |+----+ |+----+ |   |  %s", CLR_CYAN);
    printFit(badge, 10);
    printf("%s |\n", CLR_RESET);
    printf("                             | ~~ | || ~~ | || ~~ | |    \\___________|\n");
    printf("                             | C+ | || AI | || DB | |\n");
    printf("                             |    | ||    | ||    | |\n");
    printf("                             |____|/ |____|/ |____|/\n");
    printf("                         ==============================\n");
    printf("                      ===[ %s ]===\n\n", T("Каталог / Всі книги у фонді", "Catalog / All books"));
}

static void printSearchBookHeader(void) {
    printf("\n\n");
    printf("                     .---------.\n");
    printf("         .-----.    /         /|     %s.---.%s\n", CLR_CYAN, CLR_RESET);
    printf("        | [A-M] |  +---------+ |    %s/     \\%s\n", CLR_CYAN, CLR_RESET);
    printf("        |-------|  |  ~~~~~  | |   %s|   %s?%s   |%s\n", CLR_CYAN, CLR_YELLOW, CLR_CYAN, CLR_RESET);
    printf("        | [N-Z] |  |  ~~~~~  | |    %s\\     /%s\n", CLR_CYAN, CLR_RESET);
    printf("        '-------'  |         |/      %s'---'\\%s\n", CLR_CYAN, CLR_RESET);
    printf("       ============+=========+=============%s \\ %s======\n", CLR_CYAN, CLR_RESET);
    printf("                ===[ %s ]===\n\n", T("Пошук книги у фонді", "Search book in stock"));
}

static void printAvailableHeader(void) {
    printf("\n\n\n       .---------.\n");
    printf("      /         /|     .---.\n");
    printf("     +---------+ |    /     \\\n");
    printf("     |  ~~~~~  | |   |   +   |\n");
    printf("     |  ~~~~~  | |    \\     /\n");
    printf("     |         |/      '---'\\\n");
    printf("     +---------+             \\\n");
    printf("     [ %s ]\n\n", T("Доступні книги зараз", "Books available now"));
}

static void printIssueBookHeader(void) {
    printf("\n\n");
    printf("                      .---------.____\n");
    printf("               %s*%s     /         /|    |   %s-->%s\n", CLR_CYAN, CLR_RESET, CLR_CYAN, CLR_RESET);
    printf("                    +---------+ |%sOUT %s|  %s-->%s\n", CLR_YELLOW, CLR_RESET, CLR_CYAN, CLR_RESET);
    printf("            %s.%s       |  ~~~~~  | |____|\n", CLR_CYAN, CLR_RESET);
    printf("                    |  ~~~~~  | |      %s*%s\n", CLR_CYAN, CLR_RESET);
    printf("                    |         |/\n");
    printf("             =======+=========+==========\n");
    printf("                 ===[ %s ]===\n\n", T("Видача книги читачу", "Issue book to reader"));
}

static void printReturnBookHeader(void) {
    printf("\n\n");
    printf("               %s*%s      .---------.          %s/%s\n", CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET);
    printf("                     /         /|         %s/%s\n", CLR_GREEN, CLR_RESET);
    printf("            %s.%s       +---------+ |   %s\\    /%s   %s*%s\n", CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET);
    printf("                    |  ~~~~~  | |    %s\\  /%s\n", CLR_GREEN, CLR_RESET);
    printf("                    |  ~~~~~  | |     %s\\/%s     %s.%s\n", CLR_GREEN, CLR_RESET, CLR_GREEN, CLR_RESET);
    printf("                    |         |/\n");
    printf("             =======+=========+=============\n");
    printf("              ===[ %s ]===\n\n", T("Повернення книги у фонд", "Return book to stock"));
}

static void printDebtorsHeader(void) {
    printf("\n\n");
    printf("                      .---------.\n");
    printf("          %s.-----.%s    /         /|      %s_%s\n", CLR_YELLOW, CLR_RESET, CLR_RED, CLR_RESET);
    printf("           %s\\:::/%s    +---------+ |     %s| |%s\n", CLR_YELLOW, CLR_RESET, CLR_RED, CLR_RESET);
    printf("            %s) (%s     |  ~~~~~  | |     %s| |%s\n", CLR_YELLOW, CLR_RESET, CLR_RED, CLR_RESET);
    printf("           %s/ . \\%s    |  ~~~~~  | |     %s|_|%s\n", CLR_YELLOW, CLR_RESET, CLR_RED, CLR_RESET);
    printf("          %s'-----'%s   |         |/      %s(_)%s\n", CLR_YELLOW, CLR_RESET, CLR_RED, CLR_RESET);
    printf("         ===========+=========+=============\n");
    printf("                ===[ %s ]===\n\n", T("Перевірка боржників", "Debtors check"));
}

static void printBestSellerHeader(void) {
    printf("\n\n");
    printf("                      .---------.      %s/\\%s\n", CLR_YELLOW, CLR_RESET);
    printf("          %s.  .  .%s    /         /|   %s__/  \\__%s\n", CLR_YELLOW, CLR_RESET, CLR_YELLOW, CLR_RESET);
    printf("          %s|\\/|\\/|%s   +---------+ |   %s\\  **  /%s\n", CLR_YELLOW, CLR_RESET, CLR_YELLOW, CLR_RESET);
    printf("          %s|_____|%s   |  ~~~~~  | |    %s/_  _\\%s\n", CLR_YELLOW, CLR_RESET, CLR_YELLOW, CLR_RESET);
    printf("                    |  ~~~~~  | |      %s\\/%s\n", CLR_YELLOW, CLR_RESET);
    printf("                    |         |/\n");
    printf("         ===========+=========+==============\n");
    printf("               ===[ %s ]===\n\n", T("Найпопулярніша книга", "Most popular book"));
}

static void printSortBooksHeader(void) {
    printf("\n\n");
    printf("                      .---------.     %s/\\  |%s\n", CLR_CYAN, CLR_RESET);
    printf("           %s^%s         /         /|    %s/  \\ |%s\n", CLR_CYAN, CLR_RESET, CLR_CYAN, CLR_RESET);
    printf("          %s/|\\%s       +---------+ |     %s||  |%s\n", CLR_CYAN, CLR_RESET, CLR_CYAN, CLR_RESET);
    printf("           %s|%s        |  ~~~~~  | |     %s|| \\ /%s\n", CLR_CYAN, CLR_RESET, CLR_CYAN, CLR_RESET);
    printf("           %s|%s        |  ~~~~~  | |     %s||  V%s\n", CLR_CYAN, CLR_RESET, CLR_CYAN, CLR_RESET);
    printf("                    |         |/\n");
    printf("         ===========+=========+=============\n");
    printf("                ===[ %s ]===\n\n", T("Сортування за роком", "Sort by year"));
}

static void printDeleteBookHeader(void) {
    printf("\n\n");
    printf("                      .---------.\n");
    printf("          %s.-----.%s    /         /|    %s\\ \\ / /%s\n", CLR_RED, CLR_RESET, CLR_RED, CLR_RESET);
    printf("          %s| x x |%s   +---------+ |     %s\\ V /%s\n", CLR_RED, CLR_RESET, CLR_RED, CLR_RESET);
    printf("          %s| | | |%s   |  ~~~~~  | |     %s/ . \\%s\n", CLR_RED, CLR_RESET, CLR_RED, CLR_RESET);
    printf("          %s'-----'%s   |  ~~~~~  | |    %s/_/ \\_\\%s\n", CLR_RED, CLR_RESET, CLR_RED, CLR_RESET);
    printf("                    |         |/\n");
    printf("         ===========+=========+=============\n");
    printf("                 ===[ %s ]===\n\n", T("Видалення книги", "Delete book"));
}

static void printUndoHeader(void) {
    printf("\n\n");
    printf("                      .---------.\n");
    printf("                    /         /|     %s.----.%s\n", CLR_YELLOW, CLR_RESET);
    printf("           %s<---%s    +---------+ |    %s/  _   \\%s\n", CLR_YELLOW, CLR_RESET, CLR_YELLOW, CLR_RESET);
    printf("          %s<---%s     |  ~~~~~  | |   %s<==| |   |%s\n", CLR_YELLOW, CLR_RESET, CLR_YELLOW, CLR_RESET);
    printf("                   |  ~~~~~  | |        %s|__/%s\n", CLR_YELLOW, CLR_RESET);
    printf("                   |         |/\n");
    printf("         ==========+=========+==============\n");
    printf("              ===[ %s ]===\n\n", T("Скасування останньої дії", "Undo last action"));
}

static void freeLoans(void) {
    while (g_loans != NULL) {
        LoanNode* del = g_loans;
        g_loans = g_loans->next;
        free(del);
    }
}

static void freeOps(void) {
    while (g_undo != NULL) {
        OpNode* del = g_undo;
        g_undo = g_undo->next;
        free(del);
    }
}

static void freeAll(void) {
    freeLoans();
    freeOps();
    free(g_books.data);
    g_books.data = NULL;
    g_books.size = 0;
    g_books.capacity = 0;
}

static void* xmalloc(size_t n) {
    void* p = malloc(n);
    if (p == NULL) {
        printf("\n%s\n", T("Недостатньо пам'яті.", "Out of memory."));
        exit(1);
    }
    return p;
}

static void onInputClosed(void) {
    printf("\n%s%s%s\n", CLR_RED, T("Ввід завершено.", "Input closed."), CLR_RESET);
    freeAll();
    exit(0);
}

/* Довгий рядок обрізається до розміру буфера, зайві символи відкидаються */
static void readLineRaw(const char* prompt, char* buf, int size) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, size, stdin) == NULL) {
        onInputClosed();
    }
    size_t n = strlen(buf);
    if (n > 0 && buf[n - 1] == '\n') {
        buf[n - 1] = '\0';
    } else {
        int c;
        do {
            c = getchar();
        } while (c != '\n' && c != EOF);
    }
    n = strlen(buf);
    if (n > 0 && buf[n - 1] == '\r') {
        buf[n - 1] = '\0';
    }
}

static bool parseInt(const char* s, int* out) {
    if (*s == '\0') {
        return false;
    }
    int i = 0;
    bool neg = false;
    if (s[0] == '-' || s[0] == '+') {
        neg = (s[0] == '-');
        i = 1;
        if (s[1] == '\0') {
            return false;
        }
    }
    long long v = 0;
    for (; s[i]; i++) {
        if (!isdigit(uchar(s[i]))) {
            return false;
        }
        v = v * 10 + (s[i] - '0');
        if (v > (long long)INT_MAX + 1) {
            return false;
        }
    }
    if (neg) {
        v = -v;
    }
    if (v < INT_MIN || v > INT_MAX) {
        return false;
    }
    *out = (int)v;
    return true;
}

static void printRangePrompt(char* out, int size, const char* label, int lo, int hi) {
    snprintf(out, size, "> %s (%d-%d): ", label, lo, hi);
}

static int readInt(const char* prompt, int minV, int maxV) {
    char buf[TEXT_BUF];
    char msg[LINE_LEN];
    while (true) {
        readLineRaw(prompt, buf, sizeof buf);
        trimInPlace(buf);

        int value = 0;
        if (!parseInt(buf, &value)) {
            printError(T("Введіть ціле число.", "Enter a whole number."));
        } else if (value < minV || value > maxV) {
            snprintf(msg, sizeof msg,
                     T("Число має бути від %d до %d.", "Number must be from %d to %d."),
                     minV, maxV);
            printError(msg);
        } else {
            return value;
        }
    }
}

/* Повертає NULL, якщо текст коректний, інакше повідомлення про помилку */
static const char* validateText(const char* s, int maxLen, TextKind kind) {
    if (s[0] == '\0') {
        return T("Поле не може бути порожнім.", "Field cannot be empty.");
    }
    if ((int)strlen(s) > maxLen) {
        return T("Занадто довге значення.", "Value is too long.");
    }

    bool hasLetter = false;
    for (const char* p = s; *p; p++) {
        int c = uchar(*p);
        if (c < 32 || c > 126) {
            return T("Дозволена лише латиниця, цифри та стандартні символи.",
                     "Only Latin letters, digits and standard symbols are allowed.");
        }
        if (isalpha(c)) {
            hasLetter = true;
        }
    }

    if (kind == TK_TITLE && !hasLetter) {
        return T("Назва має містити хоча б одну літеру.",
                 "Title must contain at least one letter.");
    }

    if (kind == TK_NAME) {
        for (const char* p = s; *p; p++) {
            int c = uchar(*p);
            if (!isalpha(c) && c != ' ' && c != '-' && c != '\'' && c != '.') {
                return T("Лише літери, пробіл, '-', апостроф або крапка.",
                         "Only letters, space, '-', apostrophe or dot.");
            }
        }
        size_t n = strlen(s);
        if (!isalpha(uchar(s[0])) || !isalpha(uchar(s[n - 1]))) {
            return T("Має починатися і закінчуватися літерою.",
                     "Must start and end with a letter.");
        }
    }
    return NULL;
}

static void readText(const char* prompt, int maxLen, TextKind kind, char* out, int outSize) {
    while (true) {
        readLineRaw(prompt, out, outSize);
        trimInPlace(out);
        collapseSpaces(out);
        const char* err = validateText(out, maxLen, kind);
        if (err == NULL) {
            return;
        }
        printError(err);
    }
}

static bool askYesNo(const char* prompt) {
    char buf[TEXT_BUF];
    while (true) {
        readLineRaw(prompt, buf, sizeof buf);
        trimInPlace(buf);
        if (buf[0] != '\0' && buf[1] == '\0') {
            char c = (char)tolower(uchar(buf[0]));
            if (c == 'y') {
                return true;
            }
            if (c == 'n') {
                return false;
            }
        }
        printError(T("Введіть y або n.", "Enter y or n."));
    }
}

static void chooseLanguage(void) {
    printf("\n  Оберіть мову / Choose language:\n");
    printf("  1. Українська\n");
    printf("  2. English\n\n");
    char buf[TEXT_BUF];
    while (true) {
        readLineRaw("> 1 / 2: ", buf, sizeof buf);
        trimInPlace(buf);
        if (strcmp(buf, "1") == 0) {
            g_lang = LANG_UA;
            return;
        }
        if (strcmp(buf, "2") == 0) {
            g_lang = LANG_EN;
            return;
        }
        printError("Введіть 1 або 2 / Enter 1 or 2.");
    }
}

static void initBooks(void) {
    g_books.capacity = 4;
    g_books.size = 0;
    g_books.data = (Book*)xmalloc(sizeof(Book) * g_books.capacity);
}

static void pushBook(const Book* b) {
    if (g_books.size == g_books.capacity) {
        int newCap = g_books.capacity * 2;
        Book* grown = (Book*)realloc(g_books.data, sizeof(Book) * newCap);
        if (grown == NULL) {
            printf("\n%s\n", T("Недостатньо пам'яті.", "Out of memory."));
            exit(1);
        }
        g_books.data = grown;
        g_books.capacity = newCap;
    }
    g_books.data[g_books.size] = *b;
    g_books.size++;
}

static void removeBookAt(int index) {
    g_books.size--;
    for (int i = index; i < g_books.size; i++) {
        g_books.data[i] = g_books.data[i + 1];
    }
}

static int findBookIndexById(int id) {
    for (int i = 0; i < g_books.size; i++) {
        if (g_books.data[i].id == id) {
            return i;
        }
    }
    return -1;
}

static int findDuplicate(const char* title, const char* author) {
    for (int i = 0; i < g_books.size; i++) {
        if (equalsCI(g_books.data[i].title, title) &&
            equalsCI(g_books.data[i].author, author)) {
            return i;
        }
    }
    return -1;
}

static void addLoan(int bookId, const char* reader, int issueDay) {
    LoanNode* node = (LoanNode*)xmalloc(sizeof(LoanNode));
    node->bookId = bookId;
    snprintf(node->reader, sizeof node->reader, "%s", reader);
    node->issueDay = issueDay;
    node->next = g_loans;
    g_loans = node;
}

static LoanNode* findLoan(int bookId, const char* reader) {
    for (LoanNode* cur = g_loans; cur != NULL; cur = cur->next) {
        if (cur->bookId == bookId && equalsCI(cur->reader, reader)) {
            return cur;
        }
    }
    return NULL;
}

static int countReaderLoans(const char* reader) {
    int count = 0;
    for (const LoanNode* cur = g_loans; cur != NULL; cur = cur->next) {
        if (equalsCI(cur->reader, reader)) {
            count++;
        }
    }
    return count;
}

static bool removeLoan(int bookId, const char* reader, int issueDay) {
    LoanNode* prev = NULL;
    LoanNode* cur = g_loans;
    while (cur != NULL) {
        if (cur->bookId == bookId && cur->issueDay == issueDay &&
            equalsCI(cur->reader, reader)) {
            if (prev != NULL) {
                prev->next = cur->next;
            } else {
                g_loans = cur->next;
            }
            free(cur);
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

static void pushOp(OpType type, int bookId, const char* reader, int issueDay) {
    OpNode* node = (OpNode*)xmalloc(sizeof(OpNode));
    node->type = type;
    node->bookId = bookId;
    snprintf(node->reader, sizeof node->reader, "%s", reader);
    node->issueDay = issueDay;
    node->next = g_undo;
    g_undo = node;
}

/* Інакше undo може змінити нову книгу з таким самим ID */
static void purgeOpsForBook(int bookId) {
    OpNode* prev = NULL;
    OpNode* cur = g_undo;
    while (cur != NULL) {
        if (cur->bookId == bookId) {
            OpNode* del = cur;
            cur = cur->next;
            if (prev != NULL) {
                prev->next = cur;
            } else {
                g_undo = cur;
            }
            free(del);
        } else {
            prev = cur;
            cur = cur->next;
        }
    }
}

static int calcOverdue(int issueDay, int currentDay) {
    int overdue = currentDay - (issueDay + LOAN_DAYS);
    if (overdue < 0) {
        return 0;
    } else {
        return overdue;
    }
}

static long long calcFine(int issueDay, int currentDay) {
    return (long long)calcOverdue(issueDay, currentDay) * FINE_PER_DAY;
}

static long long totalFine(int day) {
    long long sum = 0;
    for (const LoanNode* cur = g_loans; cur != NULL; cur = cur->next) {
        sum += calcFine(cur->issueDay, day);
    }
    return sum;
}

static void showDescriptionCard(const Book* b) {
    const char* desc;
    if (g_lang == LANG_EN) {
        desc = b->descEN;
    } else {
        desc = b->descUA;
    }
    Card c;
    cardInit(&c);
    cardKvf(&c, "ID", "#%d", b->id);
    cardKv(&c, T("Назва", "Title"), b->title);
    cardKv(&c, T("Автор", "Author"), b->author);
    cardAddDescription(&c, T("Опис", "Description"), desc);
    printCard(CLR_CYAN, T("Опис книги", "Book description"), &c);
}

static void askDescription(void) {
    char buf[TEXT_BUF];
    readLineRaw(T("> ID книги для опису (Enter - пропустити): ",
                  "> Book ID for description (Enter - skip): "),
                buf, sizeof buf);
    trimInPlace(buf);
    if (buf[0] == '\0') {
        return;
    }
    int id = 0;
    if (!parseInt(buf, &id)) {
        printError(T("Введіть ціле число.", "Enter a whole number."));
        return;
    }
    int index = findBookIndexById(id);
    if (index == -1) {
        char m[LINE_LEN];
        snprintf(m, sizeof m, T("Книгу з ID #%d не знайдено.", "Book with ID #%d not found."), id);
        printError(m);
        return;
    }
    showDescriptionCard(&g_books.data[index]);
}

static void showAllBooks(void) {
    if (g_books.size == 0) {
        printError(T("У бібліотеці поки немає книг.", "There are no books in the library yet."));
        return;
    }
    printShelf();
    printBooksTable(NULL, false);
    char m[LINE_LEN];
    snprintf(m, sizeof m, T("Всього книг: %d", "Total books: %d"), g_books.size);
    printOk(m);
    askDescription();
}

static void showAvailableBooks(void) {
    int n = countVisible(NULL, true);
    if (n == 0) {
        printError(T("Зараз немає вільних книг.", "No books are available right now."));
        return;
    }
    printBooksTable(NULL, true);
    char m[LINE_LEN];
    snprintf(m, sizeof m, T("Доступних книг: %d", "Available books: %d"), n);
    printOk(m);
    askDescription();
}

static void addBook(void) {
    if (g_books.size >= MAX_BOOKS) {
        char m[LINE_LEN];
        snprintf(m, sizeof m, T("Досягнуто ліміт каталогу (%d книг).",
                                "Catalog limit reached (%d books)."), MAX_BOOKS);
        printError(m);
        return;
    }

    char p[LINE_LEN];
    printRangePrompt(p, sizeof p, T("ID книги", "Book ID"), MIN_ID, MAX_ID);
    int id = readInt(p, MIN_ID, MAX_ID);
    if (findBookIndexById(id) != -1) {
        char m[LINE_LEN];
        snprintf(m, sizeof m, T("Книга з ID #%d вже існує.", "Book with ID #%d already exists."), id);
        printError(m);
        return;
    }

    char title[LINE_LEN];
    char author[LINE_LEN];
    snprintf(p, sizeof p, "> %s (max %d): ",
             T("Назва (латиницею)", "Title (Latin)"), MAX_TITLE_LEN);
    readText(p, MAX_TITLE_LEN, TK_TITLE, title, sizeof title);
    snprintf(p, sizeof p, "> %s (max %d): ",
             T("Автор (латиницею)", "Author (Latin)"), MAX_AUTHOR_LEN);
    readText(p, MAX_AUTHOR_LEN, TK_NAME, author, sizeof author);

    int dup = findDuplicate(title, author);
    if (dup != -1) {
        char m[LINE_LEN];
        snprintf(m, sizeof m,
                 T("Така книга вже є в каталозі (ID #%d).", "This book is already in the catalog (ID #%d)."),
                 g_books.data[dup].id);
        printError(m);
        return;
    }

    printRangePrompt(p, sizeof p, T("Рік видання", "Publication year"), MIN_YEAR, CURRENT_YEAR);
    int year = readInt(p, MIN_YEAR, CURRENT_YEAR);
    printRangePrompt(p, sizeof p, T("Кількість примірників", "Number of copies"), 1, MAX_COPIES);
    int copies = readInt(p, 1, MAX_COPIES);

    char desc[TEXT_BUF] = "";
    if (askYesNo(T("Додати опис книги? (y/n): ", "Add a description? (y/n): "))) {
        snprintf(p, sizeof p, "> %s (max %d): ",
                 T("Опис (латиницею)", "Description (Latin)"), DESC_MAX_CHARS);
        readText(p, DESC_MAX_CHARS, TK_FREE, desc, sizeof desc);
    }

    Book b;
    memset(&b, 0, sizeof b);
    b.id = id;
    snprintf(b.title, sizeof b.title, "%s", title);
    snprintf(b.author, sizeof b.author, "%s", author);
    b.year = year;
    b.totalCopies = copies;
    b.availableCopies = copies;
    b.borrowCount = 0;
    snprintf(b.descUA, sizeof b.descUA, "%s", desc);
    snprintf(b.descEN, sizeof b.descEN, "%s", desc);
    pushBook(&b);

    Card c;
    cardInit(&c);
    cardKvf(&c, "ID", "#%d", b.id);
    cardKv(&c, T("Назва", "Title"), b.title);
    cardKv(&c, T("Автор", "Author"), b.author);
    cardKvf(&c, T("Рік", "Year"), "%d", b.year);
    cardKvf(&c, T("Наявно", "In stock"), "%d/%d", b.availableCopies, b.totalCopies);
    printCard(CLR_GREEN, T("Книгу успішно додано", "Book added successfully"), &c);
}

static void findByName(void) {
    char query[LINE_LEN];
    readText(T("> Назва книги або автор: ", "> Book title or author: "),
             MAX_TITLE_LEN, TK_FREE, query, sizeof query);

    int n = countVisible(query, false);
    if (n == 0) {
        char m[LINE_LEN];
        snprintf(m, sizeof m,
                 T("Книг або авторів за запитом \"%s\" не знайдено.",
                   "No books or authors found for \"%s\"."), query);
        printError(m);
        return;
    }
    printBooksTable(query, false);
    char m[LINE_LEN];
    snprintf(m, sizeof m, T("Знайдено книг: %d", "Books found: %d"), n);
    printOk(m);
    askDescription();
}

/* При однакових роках порядок за ID */
static void sortByYear(bool asc) {
    if (g_books.size == 0) {
        printError(T("Список книг порожній.", "The book list is empty."));
        return;
    }
    for (int i = 0; i < g_books.size - 1; i++) {
        int target = i;
        for (int j = i + 1; j < g_books.size; j++) {
            const Book* a = &g_books.data[j];
            const Book* b = &g_books.data[target];
            bool less;
            if (a->year != b->year) {
                if (asc) {
                    less = (a->year < b->year);
                } else {
                    less = (a->year > b->year);
                }
            } else {
                less = a->id < b->id;
            }
            if (less) {
                target = j;
            }
        }
        if (target != i) {
            Book tmp = g_books.data[i];
            g_books.data[i] = g_books.data[target];
            g_books.data[target] = tmp;
        }
    }
    printOk(T("Книги відсортовано за роком видання.", "Books sorted by publication year."));
    showAllBooks();
}

static void deleteBook(void) {
    if (g_books.size == 0) {
        printError(T("Каталог порожній.", "The catalog is empty."));
        return;
    }
    char p[LINE_LEN];
    printRangePrompt(p, sizeof p, T("ID книги для видалення", "Book ID to delete"), MIN_ID, MAX_ID);
    int id = readInt(p, MIN_ID, MAX_ID);
    int index = findBookIndexById(id);
    if (index == -1) {
        char m[LINE_LEN];
        snprintf(m, sizeof m, T("Книгу з ID #%d не знайдено.", "Book with ID #%d not found."), id);
        printError(m);
        return;
    }

    const Book* b = &g_books.data[index];
    if (b->availableCopies != b->totalCopies) {
        char m[LINE_LEN];
        snprintf(m, sizeof m,
                 T("Відмова: книга \"%s\" зараз на руках (%d/%d вільних).",
                   "Denied: book \"%s\" is currently on loan (%d/%d available)."),
                 b->title, b->availableCopies, b->totalCopies);
        printError(m);
        return;
    }

    char title[LINE_LEN];
    snprintf(title, sizeof title, "%s", b->title);
    purgeOpsForBook(id);
    removeBookAt(index);

    Card c;
    cardInit(&c);
    cardKvf(&c, "ID", "#%d", id);
    cardKv(&c, T("Назва", "Title"), title);
    cardKv(&c, T("Статус", "Status"), T("Списано з каталогу", "Removed from catalog"));
    cardAdd(&c, T("Історію скасування для неї очищено",
                  "Undo history for this book has been cleared"));
    printCard(CLR_GREEN, T("Книгу видалено з фонду", "Book removed from stock"), &c);
}

static void issueBook(void) {
    if (g_books.size == 0) {
        printError(T("Каталог порожній, видавати нічого.", "The catalog is empty, nothing to issue."));
        return;
    }

    int id = readInt(T("> ID книги для видачі: ", "> Book ID to issue: "), MIN_ID, MAX_ID);
    int index = findBookIndexById(id);
    if (index == -1) {
        char m[LINE_LEN];
        snprintf(m, sizeof m, T("Книгу з ID #%d не знайдено.", "Book with ID #%d not found."), id);
        printError(m);
        return;
    }

    Book* book = &g_books.data[index];
    if (book->availableCopies <= 0) {
        char m[LINE_LEN];
        snprintf(m, sizeof m,
                 T("Відмова: немає вільних примірників \"%s\".",
                   "Denied: no copies of \"%s\" are available."), book->title);
        printError(m);
        return;
    }

    char reader[LINE_LEN];
    readText(T("> Ім'я читача: ", "> Reader name: "), MAX_READER_LEN, TK_NAME,
             reader, sizeof reader);

    if (findLoan(id, reader) != NULL) {
        char m[LINE_LEN];
        snprintf(m, sizeof m,
                 T("Читач %s вже має цю книгу на руках.", "Reader %s already has this book."), reader);
        printError(m);
        return;
    }
    if (countReaderLoans(reader) >= MAX_BOOKS_PER_READER) {
        char m[LINE_LEN];
        snprintf(m, sizeof m,
                 T("Відмова: у читача %s вже максимум книг (%d).",
                   "Denied: reader %s already has the maximum of %d books."),
                 reader, MAX_BOOKS_PER_READER);
        printError(m);
        return;
    }

    char p[LINE_LEN];
    printRangePrompt(p, sizeof p, T("День видачі", "Issue day"), MIN_DAY, MAX_DAY);
    int day = readInt(p, MIN_DAY, MAX_DAY);

    book->availableCopies--;
    book->borrowCount++;
    addLoan(id, reader, day);
    pushOp(OP_ISSUE, id, reader, day);

    Card c;
    cardInit(&c);
    cardKv(&c, T("Книга", "Book"), book->title);
    cardKv(&c, T("Читач", "Reader"), reader);
    cardKvf(&c, T("Видача", "Issued"), T("день %d", "day %d"), day);
    cardKvf(&c, T("Термін", "Due"), T("до дня %d", "by day %d"), day + LOAN_DAYS);
    cardKvf(&c, T("Вільних", "Available"), "%d/%d", book->availableCopies, book->totalCopies);
    printCard(CLR_GREEN, T("Книгу успішно видано", "Book issued successfully"), &c);
}

static void returnBook(void) {
    if (g_books.size == 0) {
        printError(T("Каталог порожній, повертати нічого.", "The catalog is empty, nothing to return."));
        return;
    }

    int id = readInt(T("> ID книги для повернення: ", "> Book ID to return: "), MIN_ID, MAX_ID);
    int index = findBookIndexById(id);
    if (index == -1) {
        char m[LINE_LEN];
        snprintf(m, sizeof m, T("Книгу з ID #%d не знайдено.", "Book with ID #%d not found."), id);
        printError(m);
        return;
    }

    char reader[LINE_LEN];
    readText(T("> Ім'я читача: ", "> Reader name: "), MAX_READER_LEN, TK_NAME,
             reader, sizeof reader);

    LoanNode* loan = findLoan(id, reader);
    if (loan == NULL) {
        char m[LINE_LEN];
        snprintf(m, sizeof m,
                 T("У читача %s немає цієї книги.", "Reader %s does not have this book."), reader);
        printError(m);
        return;
    }

    /* Копіюємо дані до removeLoan, після нього вказівник на позичку недійсний */
    int issueDay = loan->issueDay;
    char realName[LINE_LEN];
    snprintf(realName, sizeof realName, "%s", loan->reader);

    char p[LINE_LEN];
    snprintf(p, sizeof p, T("> День повернення (%d-%d): ", "> Return day (%d-%d): "),
             issueDay, MAX_DAY);
    int day = readInt(p, issueDay, MAX_DAY);

    int overdue = calcOverdue(issueDay, day);
    long long fine = calcFine(issueDay, day);

    removeLoan(id, realName, issueDay);
    pushOp(OP_RETURN, id, realName, issueDay);
    g_books.data[index].availableCopies++;

    Card c;
    cardInit(&c);
    cardKv(&c, T("Книга", "Book"), g_books.data[index].title);
    cardKv(&c, T("Читач", "Reader"), realName);
    cardKvf(&c, T("Період", "Period"), T("день %d -> день %d", "day %d -> day %d"),
            issueDay, day);
    cardKvf(&c, T("Прострочка", "Overdue"), T("%d дн.", "%d days"), overdue);
    cardKvf(&c, T("Штраф", "Fine"), T("%lld грн", "%lld UAH"), fine);
    printCard(CLR_GREEN, T("Книгу успішно прийнято", "Book returned successfully"), &c);
}

static void debtorsOnDay(void) {
    char p[LINE_LEN];
    printRangePrompt(p, sizeof p, T("День перевірки", "Check day"), MIN_DAY, MAX_DAY);
    int day = readInt(p, MIN_DAY, MAX_DAY);

    const int DW[4] = { 20, 24, 12, 10 };
    int debtors = 0;
    bool headerPrinted = false;

    for (const LoanNode* cur = g_loans; cur != NULL; cur = cur->next) {
        int overdue = calcOverdue(cur->issueDay, day);
        if (overdue <= 0) {
            continue;
        }
        if (!headerPrinted) {
            const char* head[4] = {
                T("Читач", "Reader"), T("Книга", "Book"),
                T("Прострочка", "Overdue"), T("Штраф", "Fine")
            };
            printSepLine(DW, 4);
            printRowCells(DW, head, 4);
            printSepLine(DW, 4);
            headerPrinted = true;
        }
        debtors++;

        int index = findBookIndexById(cur->bookId);
        const char* title;
        if (index != -1) {
            title = g_books.data[index].title;
        } else {
            title = T("(видалено)", "(deleted)");
        }

        char ob[32], fb[32];
        snprintf(ob, sizeof ob, T("%d дн.", "%d days"), overdue);
        snprintf(fb, sizeof fb, T("%lld грн", "%lld UAH"), calcFine(cur->issueDay, day));
        const char* cells[4] = { cur->reader, title, ob, fb };
        printRowCells(DW, cells, 4);
    }

    if (debtors == 0) {
        char m[LINE_LEN];
        snprintf(m, sizeof m, T("На день %d боржників немає.", "No debtors on day %d."), day);
        printOk(m);
        return;
    }
    printSepLine(DW, 4);
    char m[LINE_LEN];
    snprintf(m, sizeof m,
             T("Боржників: %d. Загальна сума штрафів на день %d: %lld грн",
               "Debtors: %d. Total fines on day %d: %lld UAH"),
             debtors, day, totalFine(day));
    printError(m);
}

static void bestSeller(void) {
    int maxCount = 0;
    for (int i = 0; i < g_books.size; i++) {
        if (g_books.data[i].borrowCount > maxCount) {
            maxCount = g_books.data[i].borrowCount;
        }
    }
    if (maxCount == 0) {
        printError(T("Видач ще не було.", "No books have been issued yet."));
        return;
    }
    for (int i = 0; i < g_books.size; i++) {
        const Book* b = &g_books.data[i];
        if (b->borrowCount == maxCount) {
            Card c;
            cardInit(&c);
            cardKvf(&c, "ID", "#%d", b->id);
            cardKv(&c, T("Назва", "Title"), b->title);
            cardKv(&c, T("Автор", "Author"), b->author);
            cardKvf(&c, T("Видано", "Issued"), T("%d раз(ів)", "%d time(s)"), maxCount);
            printCard(CLR_GREEN, T("Лідер читацького рейтингу", "Reader rating leader"), &c);
        }
    }
}

static const char* opName(OpType t) {
    if (t == OP_ISSUE) {
        return T("ВИДАЧА", "ISSUE");
    } else {
        return T("ПОВЕРНЕННЯ", "RETURN");
    }
}

static void undoLastOperation(void) {
    if (g_undo == NULL) {
        printError(T("Немає операцій для скасування.", "No operations to undo."));
        return;
    }

    /* Дію знімаємо зі стеку в будь-якому разі, навіть якщо скасувати не вдасться */
    OpNode* op = g_undo;
    g_undo = op->next;

    int index = findBookIndexById(op->bookId);
    if (index == -1) {
        printError(T("Неможливо скасувати: книгу вже видалено.",
                     "Cannot undo: the book has already been deleted."));
        free(op);
        return;
    }

    Book* book = &g_books.data[index];
    char desc[LINE_LEN];
    snprintf(desc, sizeof desc, "%s (#%d, %s)",
             opName(op->type), op->bookId, op->reader);

    char m[LINE_LEN];
    if (op->type == OP_ISSUE) {
        if (removeLoan(op->bookId, op->reader, op->issueDay)) {
            book->availableCopies++;
            book->borrowCount--;
            snprintf(m, sizeof m, T("Скасовано операцію %s.", "Undone: %s."), desc);
            printOk(m);
        } else {
            printError(T("Неможливо скасувати: позичку не знайдено.",
                         "Cannot undo: loan not found."));
        }
    } else {
        if (book->availableCopies <= 0) {
            printError(T("Неможливо скасувати: немає вільних примірників.",
                         "Cannot undo: no copies available."));
        } else if (countReaderLoans(op->reader) >= MAX_BOOKS_PER_READER) {
            printError(T("Неможливо скасувати: у читача вже максимум книг.",
                         "Cannot undo: reader already has the maximum number of books."));
        } else {
            addLoan(op->bookId, op->reader, op->issueDay);
            book->availableCopies--;
            snprintf(m, sizeof m, T("Скасовано операцію %s.", "Undone: %s."), desc);
            printOk(m);
        }
    }

    free(op);
}

static void addSeedBook(int id, const char* title, const char* author, int year, int copies,
                        const char* descUA, const char* descEN) {
    Book b;
    memset(&b, 0, sizeof b);
    b.id = id;
    snprintf(b.title, sizeof b.title, "%s", title);
    snprintf(b.author, sizeof b.author, "%s", author);
    b.year = year;
    b.totalCopies = copies;
    b.availableCopies = copies;
    b.borrowCount = 0;
    snprintf(b.descUA, sizeof b.descUA, "%s", descUA);
    snprintf(b.descEN, sizeof b.descEN, "%s", descEN);
    pushBook(&b);
}

/* Без перевірок доступності, лише для тестових даних */
static void seedIssue(int id, const char* reader, int day) {
    int index = findBookIndexById(id);
    if (index == -1) {
        return;
    }
    g_books.data[index].availableCopies--;
    g_books.data[index].borrowCount++;
    addLoan(id, reader, day);
    pushOp(OP_ISSUE, id, reader, day);
}

static void loadTestData(void) {
    /* 3 примірники Kobzar: після двох видач один лишається вільним */
    addSeedBook(1, "Kobzar", "Shevchenko", 1840, 3,
                "Збірка поезій Тараса Шевченка, що стала основою нової української "
                "літератури. Твори про долю України, кріпацтво та прагнення волі.",
                "Collection of poems by Taras Shevchenko, the foundation of modern "
                "Ukrainian literature. Works about Ukraine's fate, serfdom and the "
                "longing for freedom.");
    addSeedBook(2, "Clean Code", "Martin", 2008, 1,
                "Книга Роберта Мартіна про написання чистого, зрозумілого коду: "
                "імена, функції, тести та рефакторинг.",
                "Robert C. Martin's guide to writing clean, readable and maintainable "
                "code: naming, functions, tests and refactoring.");

    seedIssue(1, "Ann", 1);
    seedIssue(2, "Ann", 1);
    seedIssue(1, "Bob", 3);
}

int main(void) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    const bool USE_TEST_DATA = true;

    chooseLanguage();

    initBooks();
    if (USE_TEST_DATA) {
        loadTestData();
    }

    printSplashScreen();

    while (true) {
        printMainMenu();
        int choice = readInt(T("Оберіть пункт меню: ", "Choose menu item: "),
                             MENU_MIN, MENU_MAX);

        if (choice == 0) {
            printf("%s\n", T("Вихід з програми...", "Exiting program..."));
            break;
        }
        switch (choice) {
        case 1:
            printAddBookHeader();
            addBook();
            break;
        case 2:
            printAllBooksHeader();
            showAllBooks();
            break;
        case 3:
            printSearchBookHeader();
            findByName();
            break;
        case 4:
            printIssueBookHeader();
            issueBook();
            break;
        case 5:
            printReturnBookHeader();
            returnBook();
            break;
        case 6:
            printDebtorsHeader();
            debtorsOnDay();
            break;
        case 7:
            printBestSellerHeader();
            bestSeller();
            break;
        case 8: {
            printSortBooksHeader();
            const int SW = 38;
            printf("  +");
            repeatChar('-', SW + 2);
            printf("+\n");
            printf("  | ");
            printFit(T("1. За зростанням (старіші -> новіші)",
                       "1. Ascending (oldest -> newest)"), SW);
            printf(" |\n");
            printf("  | ");
            printFit(T("2. За спаданням  (новіші -> старіші)",
                       "2. Descending (newest -> oldest)"), SW);
            printf(" |\n");
            printf("  +");
            repeatChar('-', SW + 2);
            printf("+\n");
            int dir = readInt(T("> Оберіть напрямок (1-2): ",
                                "> Choose direction (1-2): "), 1, 2);
            sortByYear(dir == 1);
            break;
        }
        case 9:
            printDeleteBookHeader();
            deleteBook();
            break;
        case 10:
            printUndoHeader();
            undoLastOperation();
            break;
        case 11:
            printAvailableHeader();
            showAvailableBooks();
            break;
        default:
            break;
        }
    }

    freeAll();
    return 0;
}