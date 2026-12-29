#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql.h>
#ifdef _WIN32
#include <conio.h>
#endif

#define MAX_ITEMS 20

struct Item {
    char name[51];
    double price;
    int qty;
};

MYSQL *con;

void readText(const char *msg, char *out, int size) {
    printf("%s", msg);
    fflush(stdout);
    if (!fgets(out, size, stdin)) exit(0);
    if (!strchr(out, '\n')) {            /* discard extra characters */
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
    out[strcspn(out, "\r\n")] = '\0';
}

double readNumber(const char *msg) {
    char buf[32], *end;
    double v;
    while (1) {
        readText(msg, buf, sizeof buf);
        v = strtod(buf, &end);
        if (end != buf && *end == '\0' && v >= 0 && v <= 1000000) return v;
        printf("Enter a valid number.\n");
    }
}

void readPassword(char *out, int size) {
#ifdef _WIN32
    int i = 0, c;
    printf("MySQL root password: ");
    while ((c = _getch()) != '\r') {
        if (c == '\b') { if (i > 0) { i--; printf("\b \b"); } }
        else if (i < size - 1) { out[i++] = (char)c; printf("*"); }
    }
    out[i] = '\0';
    printf("\n");
#else
    readText("MySQL root password: ", out, size);
#endif
}

int runQuery(const char *q) {
    if (mysql_query(con, q)) {
        printf("Database error: %s\n", mysql_error(con));
        return 0;
    }
    return 1;
}

void addDress(void) {
    char name[51], safe[101], q[256];
    double price;
    readText("Dress name: ", name, sizeof name);
    if (name[0] == '\0') { printf("Name cannot be empty.\n"); return; }
    price = readNumber("Price: ");
    mysql_real_escape_string(con, safe, name, strlen(name));
    snprintf(q, sizeof q, "INSERT INTO dresses(name,price) VALUES('%s',%.2f)", safe, price);
    if (runQuery(q)) printf("Dress added.\n");
}

void viewDresses(void) {
    MYSQL_RES *res;
    MYSQL_ROW row;
    if (!runQuery("SELECT id,name,price FROM dresses ORDER BY id")) return;
    res = mysql_store_result(con);
    if (!res) return;
    printf("\n%-5s %-25s %10s\n", "ID", "Name", "Price");
    while ((row = mysql_fetch_row(res)))
        printf("%-5s %-25s %10s\n", row[0], row[1], row[2]);
    mysql_free_result(res);
}

void updatePrice(void) {
    char q[128];
    int id;
    double price;
    viewDresses();
    id = (int)readNumber("Dress ID to update: ");
    price = readNumber("New price: ");
    snprintf(q, sizeof q, "UPDATE dresses SET price=%.2f WHERE id=%d", price, id);
    if (runQuery(q))
        printf(mysql_affected_rows(con) ? "Price updated.\n" : "No change made.\n");
}

void deleteDress(void) {
    char q[128];
    int id;
    viewDresses();
    id = (int)readNumber("Dress ID to delete: ");
    snprintf(q, sizeof q, "DELETE FROM dresses WHERE id=%d", id);
    if (runQuery(q))
        printf(mysql_affected_rows(con) ? "Dress deleted.\n" : "ID not found.\n");
}

/* 10% off from Rs.5000, 5% off from Rs.2000 */
double getDiscount(double total) {
    if (total >= 5000) return total * 0.10;
    if (total >= 2000) return total * 0.05;
    return 0;
}

int findDress(int id, struct Item *item) {
    char q[128];
    MYSQL_RES *res;
    MYSQL_ROW row;
    int found = 0;
    snprintf(q, sizeof q, "SELECT name,price FROM dresses WHERE id=%d", id);
    if (!runQuery(q)) return 0;
    res = mysql_store_result(con);
    if (!res) return 0;
    if ((row = mysql_fetch_row(res))) {
        snprintf(item->name, sizeof item->name, "%s", row[0]);
        item->price = atof(row[1]);
        found = 1;
    }
    mysql_free_result(res);
    return found;
}

void makeBill(void) {
    struct Item cart[MAX_ITEMS];
    char customer[51], safe[101], q[512];
    int count = 0, id, i;
    double total = 0, discount, final;

    readText("Customer name: ", customer, sizeof customer);
    viewDresses();

    while (count < MAX_ITEMS) {
        id = (int)readNumber("Dress ID (0 to finish): ");
        if (id == 0) break;
        if (!findDress(id, &cart[count])) { printf("ID not found.\n"); continue; }
        cart[count].qty = (int)readNumber("Quantity: ");
        if (cart[count].qty < 1) { printf("Quantity must be 1 or more.\n"); continue; }
        total += cart[count].price * cart[count].qty;
        count++;
    }
    if (count == 0) { printf("No items. Bill cancelled.\n"); return; }

    discount = getDiscount(total);
    final = total - discount;

    mysql_real_escape_string(con, safe, customer, strlen(customer));
    snprintf(q, sizeof q,
             "INSERT INTO bills(customer,total,discount,final_amount) VALUES('%s',%.2f,%.2f,%.2f)",
             safe, total, discount, final);
    if (!runQuery(q)) return;

    printf("\n============ DRESS SHOP BILL ============\n");
    printf("Bill No : %llu\nCustomer: %s\n\n",
           (unsigned long long)mysql_insert_id(con), customer);
    printf("%-18s %4s %8s %9s\n", "Item", "Qty", "Price", "Amount");
    for (i = 0; i < count; i++)
        printf("%-18.18s %4d %8.2f %9.2f\n", cart[i].name, cart[i].qty,
               cart[i].price, cart[i].price * cart[i].qty);
    printf("-----------------------------------------\n");
    printf("Total    : %10.2f\nDiscount : %10.2f\nPayable  : %10.2f\n", total, discount, final);
}

void viewBills(void) {
    MYSQL_RES *res;
    MYSQL_ROW row;
    if (!runQuery("SELECT bill_no,customer,final_amount,bill_date FROM bills ORDER BY bill_no")) return;
    res = mysql_store_result(con);
    if (!res) return;
    printf("\n%-6s %-20s %10s  %s\n", "No", "Customer", "Amount", "Date");
    while ((row = mysql_fetch_row(res)))
        printf("%-6s %-20s %10s  %s\n", row[0], row[1], row[2], row[3]);
    mysql_free_result(res);
}

int main(void) {
    char password[64];
    int choice;

    readPassword(password, sizeof password);
    con = mysql_init(NULL);
    if (!con || !mysql_real_connect(con, "localhost", "root", password,
                                    "dressshop", 3306, NULL, 0)) {
        printf("Connection failed: %s\n", con ? mysql_error(con) : "init error");
        return 1;
    }
    printf("Connected to database.\n");

    do {
        printf("\n===== DRESS SHOP BILLING =====\n");
        printf("1. Add Dress\n2. View Dresses\n3. Update Price\n4. Delete Dress\n");
        printf("5. New Bill\n6. View Bills\n0. Exit\n");
        choice = (int)readNumber("Choice: ");
        switch (choice) {
            case 1: addDress(); break;
            case 2: viewDresses(); break;
            case 3: updatePrice(); break;
            case 4: deleteDress(); break;
            case 5: makeBill(); break;
            case 6: viewBills(); break;
            case 0: printf("Thank you!\n"); break;
            default: printf("Invalid choice.\n");
        }
    } while (choice != 0);

    mysql_close(con);
    return 0;
}
