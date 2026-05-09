/*
 * HOTEL TAKEAWAY SYSTEM - Backend
 * Data Structures used:
 *   1. Linked List     — stores all orders dynamically
 *   2. Queue           — normal order processing (FIFO)
 *   3. Priority Queue  — orders with <=3 items served first
 *   4. Stack           — undo last item added to cart
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ─────────────────────────────────────────────
//  STRUCTS
// ─────────────────────────────────────────────

typedef struct {
    int   id;
    char  name[50];
    float price;
    int   is_available;
} MenuItem;

// Node for Linked List of orders
typedef struct OrderNode {
    int   token;
    int   item_ids[20];
    int   item_count;
    float total;
    int   is_paid;
    int   is_ready;
    struct OrderNode* next;
} OrderNode;

// Node for Stack (cart undo)
typedef struct StackNode {
    int item_id;
    struct StackNode* next;
} StackNode;

// ─────────────────────────────────────────────
//  GLOBAL DATA
// ─────────────────────────────────────────────

MenuItem menu[] = {
    {1, "Chicken Biryani",      120.0, 1},
    {2, "Veg Fried Rice",        80.0, 1},
    {3, "Paneer Butter Masala", 110.0, 1},
    {4, "Chicken Burger",        90.0, 0},
    {5, "Masala Dosa",           60.0, 1},
    {6, "Cold Coffee",           50.0, 1},
};
int menu_count = 6;

// Linked list head
OrderNode* order_list      = NULL;
int        next_token      = 101;

// Priority Queue — two queues
OrderNode* high_front = NULL; OrderNode* high_rear = NULL;
OrderNode* norm_front = NULL; OrderNode* norm_rear = NULL;

// Stack for cart
StackNode* cart_stack = NULL;
int        cart_items[20];
int        cart_count = 0;

// ─────────────────────────────────────────────
//  HELPERS
// ─────────────────────────────────────────────

void print_line() { printf("─────────────────────────────────────────\n"); }

MenuItem* find_item(int id) {
    for (int i = 0; i < menu_count; i++)
        if (menu[i].id == id) return &menu[i];
    return NULL;
}

// ─────────────────────────────────────────────
//  STACK — Cart with Undo
// ─────────────────────────────────────────────

void stack_push(int item_id) {
    StackNode* node = (StackNode*)malloc(sizeof(StackNode));
    node->item_id   = item_id;
    node->next      = cart_stack;
    cart_stack      = node;
    cart_items[cart_count++] = item_id;
    printf("  [Stack PUSH] Item added.\n");
}

int stack_pop() {
    if (!cart_stack) { printf("  Cart empty, nothing to undo.\n"); return -1; }
    StackNode* top = cart_stack;
    int id         = top->item_id;
    cart_stack     = top->next;
    free(top);
    if (cart_count > 0) cart_count--;
    printf("  [Stack POP] Last item removed (undo).\n");
    return id;
}

void show_cart() {
    if (!cart_stack) { printf("  Cart is empty.\n"); return; }
    StackNode* cur = cart_stack;
    float total = 0;
    printf("  Cart (most recent first):\n");
    while (cur) {
        MenuItem* m = find_item(cur->item_id);
        if (m) { printf("    - %-25s Rs.%.0f\n", m->name, m->price); total += m->price; }
        cur = cur->next;
    }
    printf("  Cart Total: Rs.%.2f\n", total);
}

// ─────────────────────────────────────────────
//  LINKED LIST — Order Storage
// ─────────────────────────────────────────────

OrderNode* ll_add_order(int* items, int count, float total) {
    OrderNode* node  = (OrderNode*)malloc(sizeof(OrderNode));
    node->token      = next_token++;
    node->item_count = count;
    node->total      = total;
    node->is_paid    = 0;
    node->is_ready   = 0;
    node->next       = NULL;
    for (int i = 0; i < count; i++) node->item_ids[i] = items[i];

    // Append to end of linked list
    if (!order_list) { order_list = node; }
    else {
        OrderNode* cur = order_list;
        while (cur->next) cur = cur->next;
        cur->next = node;
    }
    printf("  [Linked List] Order #%d added.\n", node->token);
    return node;
}

OrderNode* ll_find_order(int token) {
    OrderNode* cur = order_list;
    while (cur) { if (cur->token == token) return cur; cur = cur->next; }
    return NULL;
}

// ─────────────────────────────────────────────
//  QUEUE — Priority Order Processing
// ─────────────────────────────────────────────

void enqueue(OrderNode* o) {
    OrderNode* copy  = (OrderNode*)malloc(sizeof(OrderNode));
    *copy            = *o;
    copy->next       = NULL;

    if (o->item_count <= 3) {
        // HIGH priority queue
        if (!high_rear) { high_front = high_rear = copy; }
        else            { high_rear->next = copy; high_rear = copy; }
        printf("  [Queue] Token #%d → HIGH PRIORITY queue (<=3 items)\n", o->token);
    } else {
        // Normal queue
        if (!norm_rear) { norm_front = norm_rear = copy; }
        else            { norm_rear->next = copy; norm_rear = copy; }
        printf("  [Queue] Token #%d → Normal queue\n", o->token);
    }
}

OrderNode* dequeue() {
    // Always serve high priority first
    if (high_front) {
        OrderNode* o = high_front;
        high_front   = high_front->next;
        if (!high_front) high_rear = NULL;
        printf("  [Dequeue] HIGH PRIORITY order #%d\n", o->token);
        return o;
    }
    if (norm_front) {
        OrderNode* o = norm_front;
        norm_front   = norm_front->next;
        if (!norm_front) norm_rear = NULL;
        printf("  [Dequeue] Normal order #%d\n", o->token);
        return o;
    }
    printf("  No orders in queue.\n");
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
    for (int i = 0; i < menu_count; i++)
        printf("%-4d %-25s Rs.%-5.0f %s\n",
            menu[i].id, menu[i].name, menu[i].price,
            menu[i].is_available ? "Available" : "Not Available");
    print_line();
}

// ─────────────────────────────────────────────
//  CUSTOMER — PLACE ORDER
// ─────────────────────────────────────────────

void place_order() {
    // Reset cart
    while (cart_stack) stack_pop();
    cart_count = 0;

    show_menu();
    printf("Type item ID to add. 0 = done. -1 = undo last item.\n");

    while (cart_count < 20) {
        int id;
        printf("Add item (0=done, -1=undo): ");
        scanf("%d", &id);
        if (id == 0) break;
        if (id == -1) { stack_pop(); show_cart(); continue; }
        MenuItem* item = find_item(id);
        if (!item)               { printf("  Not found.\n");      continue; }
        if (!item->is_available) { printf("  Not available.\n"); continue; }
        stack_push(id);
        printf("  Added: %s (Rs.%.0f)\n", item->name, item->price);
        show_cart();
    }

    if (cart_count == 0) { printf("No items. Cancelled.\n"); return; }

    float total = 0;
    for (int i = 0; i < cart_count; i++) {
        MenuItem* m = find_item(cart_items[i]);
        if (m) total += m->price;
    }

    OrderNode* order = ll_add_order(cart_items, cart_count, total);
    enqueue(order);

    print_line();
    printf("  ORDER PLACED!\n");
    printf("  Token    : %d\n",   order->token);
    printf("  Items    : %d\n",   order->item_count);
    printf("  Total    : Rs.%.2f\n", order->total);
    printf("  Priority : %s\n",   order->item_count <= 3 ? "HIGH" : "Normal");
    print_line();
}

// ─────────────────────────────────────────────
//  CUSTOMER — VIEW BILL
// ─────────────────────────────────────────────

void view_bill() {
    int token; printf("Enter token: "); scanf("%d", &token);
    OrderNode* o = ll_find_order(token);
    if (!o) { printf("Not found.\n"); return; }
    print_line();
    printf("  BILL — Token #%d\n", o->token);
    print_line();
    for (int i = 0; i < o->item_count; i++) {
        MenuItem* m = find_item(o->item_ids[i]);
        if (m) printf("  %-25s Rs.%.0f\n", m->name, m->price);
    }
    print_line();
    printf("  TOTAL : Rs.%.2f\n", o->total);
    printf("  Status: %s\n", o->is_paid ? "PAID (Locked)" : "Unpaid");
    print_line();
}

// ─────────────────────────────────────────────
//  CUSTOMER — PAYMENT
// ─────────────────────────────────────────────

void make_payment() {
    int token; printf("Enter token: "); scanf("%d", &token);
    OrderNode* o = ll_find_order(token);
    if (!o)       { printf("Not found.\n"); return; }
    if (o->is_paid) { printf("Already paid and locked.\n"); return; }
    printf("Amount: Rs.%.2f  Confirm? (1=Yes 0=No): ", o->total);
    int c; scanf("%d", &c);
    if (c == 1) {
        o->is_paid = 1;
        print_line();
        printf("  PAYMENT SUCCESS! Token: %d\n", o->token);
        printf("  [Notification] Order confirmed!\n");
        printf("  [Notification] Manager informed.\n");
        printf("  Order LOCKED.\n");
        print_line();
    }
}

// ─────────────────────────────────────────────
//  MANAGER — VIEW ALL ORDERS
// ─────────────────────────────────────────────

void manager_order_list() {
    if (!order_list) { printf("No orders yet.\n"); return; }
    print_line();
    printf("  ALL ORDERS — Linked List Traversal\n");
    print_line();
    OrderNode* cur = order_list;
    while (cur) {
        printf("Token #%-4d | %d items | Rs.%-7.2f | %s | %s\n",
            cur->token, cur->item_count, cur->total,
            cur->is_paid  ? "Paid  " : "Unpaid",
            cur->item_count <= 3 ? "*** HIGH PRIORITY ***" : "Normal");
        for (int i = 0; i < cur->item_count; i++) {
            MenuItem* m = find_item(cur->item_ids[i]);
            if (m) printf("    -> %s\n", m->name);
        }
        cur = cur->next;
    }
    print_line();
}

// ─────────────────────────────────────────────
//  MANAGER — PROCESS NEXT FROM QUEUE
// ─────────────────────────────────────────────

void process_next_order() {
    print_line();
    printf("  PROCESSING NEXT ORDER (Priority Queue)\n");
    print_line();
    OrderNode* o = dequeue();
    if (!o) return;
    printf("  Preparing Token #%d\n", o->token);
    for (int i = 0; i < o->item_count; i++) {
        MenuItem* m = find_item(o->item_ids[i]);
        if (m) printf("    -> %s\n", m->name);
    }
    // Update is_ready in original linked list
    OrderNode* orig = ll_find_order(o->token);
    if (orig) orig->is_ready = 1;
    printf("  [Notification -> Customer] Token #%d is READY!\n", o->token);
    free(o);
    print_line();
}

// ─────────────────────────────────────────────
//  MANAGER — ITEM SUMMARY
// ─────────────────────────────────────────────

void manager_item_list() {
    int counts[10] = {0};
    OrderNode* cur = order_list;
    while (cur) {
        for (int i = 0; i < cur->item_count; i++) counts[cur->item_ids[i]]++;
        cur = cur->next;
    }
    print_line(); printf("  ITEM-WISE SUMMARY\n"); print_line();
    for (int i = 0; i < menu_count; i++)
        printf("%-25s %d orders\n", menu[i].name, counts[menu[i].id]);
    print_line();
}

// ─────────────────────────────────────────────
//  MANAGER — UPDATE AVAILABILITY
// ─────────────────────────────────────────────

void update_availability() {
    show_menu();
    int id; printf("Enter item ID to toggle: "); scanf("%d", &id);
    MenuItem* item = find_item(id);
    if (!item) { printf("Not found.\n"); return; }
    item->is_available = !item->is_available;
    printf("  %s is now: %s\n", item->name, item->is_available ? "Available" : "Not Available");
}

// ─────────────────────────────────────────────
//  MENUS
// ─────────────────────────────────────────────

void customer_menu() {
    int choice;
    while (1) {
        print_line();
        printf("  CUSTOMER PANEL\n"); print_line();
        printf("  1. View Menu\n");
        printf("  2. Place Order (Stack cart + undo)\n");
        printf("  3. View Bill\n");
        printf("  4. Make Payment\n");
        printf("  5. Back\n");
        print_line();
        printf("  Choice: "); scanf("%d", &choice);
        switch(choice) {
            case 1: show_menu();    break;
            case 2: place_order();  break;
            case 3: view_bill();    break;
            case 4: make_payment(); break;
            case 5: return;
            default: printf("Invalid.\n");
        }
    }
}

void manager_menu() {
    int choice;
    while (1) {
        print_line();
        printf("  MANAGER PANEL\n"); print_line();
        printf("  1. View All Orders (Linked List)\n");
        printf("  2. Process Next Order (Priority Queue)\n");
        printf("  3. Item-wise Summary\n");
        printf("  4. Update Availability\n");
        printf("  5. Back\n");
        print_line();
        printf("  Choice: "); scanf("%d", &choice);
        switch(choice) {
            case 1: manager_order_list();  break;
            case 2: process_next_order();  break;
            case 3: manager_item_list();   break;
            case 4: update_availability(); break;
            case 5: return;
            default: printf("Invalid.\n");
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
        printf("  DS: Linked List + Stack + Priority Queue\n");
        print_line();
        printf("  1. Customer\n");
        printf("  2. Manager\n");
        printf("  3. Exit\n");
        print_line();
        printf("  Choice: "); scanf("%d", &choice);
        switch(choice) {
            case 1: customer_menu(); break;
            case 2: manager_menu();  break;
            case 3: printf("Goodbye!\n"); return 0;
            default: printf("Invalid.\n");
        }
    }
}