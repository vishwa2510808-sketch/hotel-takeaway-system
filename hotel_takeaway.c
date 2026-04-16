/*
 * HOTEL TAKEAWAY SYSTEM - Order Placement Module
 * Covers: menu display, order placing, token, bill, payment, manager view
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ─────────────────────────────────────────────
//  DATA STRUCTURES
// ─────────────────────────────────────────────

typedef struct {
    int    id;
    char   name[50];
    float  price;
    int    is_available; // 1 = available, 0 = not
} MenuItem;

typedef struct {
    int   token;
    int   item_ids[20];
    int   item_count;
    float total;
    int   is_paid;  // 1 = paid (order locked), 0 = unpaid
    int   is_ready; // 1 = ready to collect
} Order;

// ─────────────────────────────────────────────
//  GLOBAL DATA (acts as our in-memory database)
// ─────────────────────────────────────────────

MenuItem menu[] = {
    {1, "Chicken Biryani",   120.0, 1},
    {2, "Veg Fried Rice",     80.0, 1},
    {3, "Paneer Butter Masala",110.0, 1},
    {4, "Chicken Burger",     90.0, 0}, // not available
    {5, "Masala Dosa",        60.0, 1},
    {6, "Cold Coffee",        50.0, 1},
};
int menu_count = 6;

Order orders[50];
int   order_count  = 0;
int   next_token   = 101; // tokens start from 101

// ─────────────────────────────────────────────
//  HELPER FUNCTIONS
// ─────────────────────────────────────────────

void print_line() {
    printf("─────────────────────────────────────────\n");
}

// Find a menu item by its id. Returns NULL if not found.
MenuItem* find_item(int id) {
    for (int i = 0; i < menu_count; i++)
        if (menu[i].id == id) return &menu[i];
    return NULL;
}

// Find an order by token number. Returns NULL if not found.
Order* find_order(int token) {
    for (int i = 0; i < order_count; i++)
        if (orders[i].token == token) return &orders[i];
    return NULL;
}

// ─────────────────────────────────────────────
//  DISPLAY MENU
// ─────────────────────────────────────────────

void show_menu() {
    print_line();
    printf("       MENU OF THE DAY\n");
    print_line();
    printf("%-4s %-25s %-8s %s\n", "ID", "Item", "Price", "Status");
    print_line();
    for (int i = 0; i < menu_count; i++) {
        printf("%-4d %-25s Rs.%-5.0f %s\n",
            menu[i].id,
            menu[i].name,
            menu[i].price,
            menu[i].is_available ? "Available" : "Not Available");
    }
    print_line();
}

// ─────────────────────────────────────────────
//  PLACE ORDER (Customer)
// ─────────────────────────────────────────────

void place_order() {
    Order o;
    o.token      = next_token++;
    o.item_count = 0;
    o.total      = 0;
    o.is_paid    = 0;
    o.is_ready   = 0;

    show_menu();
    printf("Enter item IDs one by one. Type 0 to stop.\n");

    while (o.item_count < 20) {
        int id;
        printf("Add item ID: ");
        scanf("%d", &id);

        if (id == 0) break;

        MenuItem* item = find_item(id);

        if (item == NULL) {
            printf("  ✗ Item not found. Try again.\n");
            continue;
        }
        if (!item->is_available) {
            printf("  ✗ Sorry, %s is not available today.\n", item->name);
            continue;
        }

        o.item_ids[o.item_count++] = id;
        o.total += item->price;
        printf("  ✓ Added: %s (Rs.%.0f)\n", item->name, item->price);
    }

    if (o.item_count == 0) {
        printf("No items added. Order cancelled.\n");
        return;
    }

    // Save order
    orders[order_count++] = o;

    print_line();
    printf("  ORDER PLACED SUCCESSFULLY!\n");
    printf("  Your Token Number : %d\n", o.token);
    printf("  Total Bill        : Rs.%.2f\n", o.total);
    print_line();
}

// ─────────────────────────────────────────────
//  VIEW BILL (Customer)
// ─────────────────────────────────────────────

void view_bill() {
    int token;
    printf("Enter your token number: ");
    scanf("%d", &token);

    Order* o = find_order(token);
    if (!o) { printf("Token not found.\n"); return; }

    print_line();
    printf("  BILL — Token #%d\n", o->token);
    print_line();
    for (int i = 0; i < o->item_count; i++) {
        MenuItem* item = find_item(o->item_ids[i]);
        if (item)
            printf("  %-25s Rs.%.0f\n", item->name, item->price);
    }
    print_line();
    printf("  TOTAL : Rs.%.2f\n", o->total);
    printf("  Status: %s\n", o->is_paid ? "PAID (Order Locked)" : "Unpaid");
    print_line();
}

// ─────────────────────────────────────────────
//  PAYMENT (Customer)
// ─────────────────────────────────────────────

void make_payment() {
    int token;
    printf("Enter your token number: ");
    scanf("%d", &token);

    Order* o = find_order(token);
    if (!o) { printf("Token not found.\n"); return; }

    if (o->is_paid) {
        printf("This order is already paid and locked.\n");
        return;
    }

    printf("Total amount due: Rs.%.2f\n", o->total);
    printf("Confirm payment? (1 = Yes, 0 = No): ");
    int confirm;
    scanf("%d", &confirm);

    if (confirm == 1) {
        o->is_paid = 1; // LOCK THE ORDER
        print_line();
        printf("  PAYMENT SUCCESSFUL!\n");
        printf("  [Notification] Order confirmed! Token: %d\n", o->token);
        printf("  [Notification] Hotel manager has been informed.\n");
        printf("  You cannot add more items now.\n");
        print_line();
    } else {
        printf("Payment cancelled.\n");
    }
}

// ─────────────────────────────────────────────
//  MANAGER — ORDER-WISE LIST
// ─────────────────────────────────────────────

void manager_order_list() {
    if (order_count == 0) {
        printf("No orders yet.\n");
        return;
    }

    print_line();
    printf("  ALL ORDERS\n");
    print_line();

    for (int i = 0; i < order_count; i++) {
        Order* o = &orders[i];
        int priority = (o->item_count <= 3); // HIGH PRIORITY if 3 or fewer items

        printf("Token #%-4d | Items: %d | Total: Rs.%-7.2f | %s | %s\n",
            o->token,
            o->item_count,
            o->total,
            o->is_paid  ? "Paid  " : "Unpaid",
            priority    ? "*** HIGH PRIORITY ***" : "Normal");

        for (int j = 0; j < o->item_count; j++) {
            MenuItem* item = find_item(o->item_ids[j]);
            if (item) printf("          → %s\n", item->name);
        }
    }
    print_line();
}

// ─────────────────────────────────────────────
//  MANAGER — ITEM-WISE LIST
// ─────────────────────────────────────────────

void manager_item_list() {
    int counts[10] = {0};

    for (int i = 0; i < order_count; i++)
        for (int j = 0; j < orders[i].item_count; j++)
            counts[orders[i].item_ids[j]]++;

    print_line();
    printf("  ITEM-WISE SUMMARY\n");
    print_line();
    printf("%-25s %s\n", "Item", "Qty Ordered");
    print_line();
    for (int i = 0; i < menu_count; i++)
        printf("%-25s %d\n", menu[i].name, counts[menu[i].id]);
    print_line();
}

// ─────────────────────────────────────────────
//  MANAGER — MARK ORDER READY
// ─────────────────────────────────────────────

void mark_order_ready() {
    int token;
    printf("Enter token to mark as ready: ");
    scanf("%d", &token);

    Order* o = find_order(token);
    if (!o) { printf("Token not found.\n"); return; }

    if (!o->is_paid) {
        printf("This order hasn't been paid yet.\n");
        return;
    }

    o->is_ready = 1;
    print_line();
    printf("  [Notification → Customer]\n");
    printf("  Your order (Token #%d) is ready!\n", token);
    printf("  Please collect at the counter.\n");
    print_line();
}

// ─────────────────────────────────────────────
//  MANAGER — UPDATE AVAILABILITY
// ─────────────────────────────────────────────

void update_availability() {
    show_menu();
    int id;
    printf("Enter item ID to toggle availability: ");
    scanf("%d", &id);

    MenuItem* item = find_item(id);
    if (!item) { printf("Item not found.\n"); return; }

    item->is_available = !item->is_available;
    printf("  ✓ %s is now marked as: %s\n",
        item->name,
        item->is_available ? "Available" : "Not Available");
}

// ─────────────────────────────────────────────
//  MENUS
// ─────────────────────────────────────────────

void customer_menu() {
    int choice;
    while (1) {
        print_line();
        printf("  CUSTOMER PANEL\n");
        print_line();
        printf("  1. View Menu\n");
        printf("  2. Place Order\n");
        printf("  3. View Bill\n");
        printf("  4. Make Payment\n");
        printf("  5. Back\n");
        print_line();
        printf("  Choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: show_menu();       break;
            case 2: place_order();     break;
            case 3: view_bill();       break;
            case 4: make_payment();    break;
            case 5: return;
            default: printf("Invalid choice.\n");
        }
    }
}

void manager_menu() {
    int choice;
    while (1) {
        print_line();
        printf("  MANAGER PANEL\n");
        print_line();
        printf("  1. View All Orders\n");
        printf("  2. View Item-wise Summary\n");
        printf("  3. Mark Order as Ready\n");
        printf("  4. Update Item Availability\n");
        printf("  5. Back\n");
        print_line();
        printf("  Choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: manager_order_list();   break;
            case 2: manager_item_list();    break;
            case 3: mark_order_ready();     break;
            case 4: update_availability();  break;
            case 5: return;
            default: printf("Invalid choice.\n");
        }
    }
}

// ─────────────────────────────────────────────
//  MAIN
// ─────────────────────────────────────────────

int main() {
    int choice;
    while (1) {
        print_line();
        printf("  HOTEL TAKEAWAY SYSTEM\n");
        print_line();
        printf("  1. Customer\n");
        printf("  2. Manager\n");
        printf("  3. Exit\n");
        print_line();
        printf("  Who are you? ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: customer_menu(); break;
            case 2: manager_menu();  break;
            case 3:
                printf("Goodbye!\n");
                return 0;
            default:
                printf("Invalid choice.\n");
        }
    }
}
