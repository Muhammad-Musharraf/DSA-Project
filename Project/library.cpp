// ==================================================================================
// ------------------- Library Management System ---------------------------------
// ==================================================================================


#include <iostream>
#include <string>
#include <cstring>
using namespace std;

// ============================== 1.CONSTANTS ==============================
const int HASH_SIZE    = 101;   // Number of buckets in the Hash Table (prime reduces collisions)
const int MAX_MEMBERS  = 200;   // Maximum registered members
const int MAX_BOOKS    = 500;   // Max books we can store in the hash table side
const int STACK_SIZE   = 500;   // Maximum undo operations we can remember

// ============================== 2.DATA STRUCTURES (Structs act like records) ==============================
// ------- Book Node (used in Linked List) ----------------
struct BookNode {
    int    bookID;        
    string title;          
    string author;          
    string category;        
    bool   isAvailable;    
    int    borrowerMemberID;
    BookNode* next;         
};

// ------- Member (used in flat array) ---------------------
struct Member {
    int    memberID;        
    string name;            
    bool   isActive;        
};
 
// ------- Queue Node (used in Queue for waiting list) -----
struct QueueNode {
    int       memberID;     
    string    memberName;   
    QueueNode* next;        
};
 
// ------- Queue (FIFO structure) --------------------------
struct Queue {
    QueueNode* front;       
    QueueNode* rear;        
    int        size;        // Current number of people waiting
};
 
// ------- Undo Action (stored in Stack) ------------------
struct UndoAction {
    string actionType;      // "ADD", "BORROW", "DELETE", "RETURN"
    int    bookID;          
    string bookTitle;      
    string bookAuthor;
    string bookCategory;
    int    memberID;       
};
 
// ------- Stack (LIFO structure) -------------------------
// Fixed-size array-based stack for undo history.
struct Stack {
    UndoAction data[STACK_SIZE]; 
    int        top;             
};
 
// ------- Hash Table -----------------------------------------
struct HashTable {
    BookNode* buckets[HASH_SIZE]; // Each bucket = head of a mini linked list
};
 

// ==============================3.GLOBAL STATE ==============================

BookNode* headBook    = nullptr;          // Head of the master Linked List of books
HashTable hashTable;                      // The Hash Table for fast lookup
Member    members[MAX_MEMBERS];           // Flat array of all registered members
int       memberCount = 0;                // How many members are currently registered
Stack     undoStack;                      // The undo stack
Queue     waitingQueues[MAX_BOOKS];       // One Queue per possible book slot


// ===================== 4.HASH FUNCTION =====================
 
// Takes a bookID integer and returns a bucket index (0 … HASH_SIZE-1).
// Using modulo of a prime number spreads IDs evenly.
int hashFunction(int bookID) {
    return bookID % HASH_SIZE;  // Simple modulo hash
}
 
//===================== 5.HASH TABLE OPERATIONS =====================
 
// --- Initialise Hash Table ---
// Set every bucket to nullptr (empty) before use.
void initHashTable() {
    for (int i = 0; i < HASH_SIZE; i++) {   
        hashTable.buckets[i] = nullptr;       // No book stored yet
    }
}
 
// Inserts a book at the FRONT of its hash bucket chain.
// WARNING: reuses BookNode->next for both the hash chain and the master
// Linked List — this corrupts the linked list. Fix: use a separate hashNext pointer.
void hashInsert(BookNode* book) {
    int index = hashFunction(book->bookID);  // Map bookID → bucket index (0..HASH_SIZE-1)
    book->next = hashTable.buckets[index];   // New node points to current bucket head
    hashTable.buckets[index] = book;         // New node becomes the new bucket head
}


 
// --- Search for a book by ID in Hash Table --- O(1) average
BookNode* hashSearch(int bookID) {
    int index = hashFunction(bookID);            
    BookNode* cur = hashTable.buckets[index];    
    while (cur != nullptr) {                    
        if (cur->bookID == bookID) return cur;   
        cur = cur->next;                         
    }
    return nullptr;                              
}
 
// --- Remove a book from Hash Table ---
void hashRemove(int bookID) {
    int index = hashFunction(bookID);            
    BookNode* cur  = hashTable.buckets[index];   
    BookNode* prev = nullptr;                    
 
    while (cur != nullptr) {                     
        if (cur->bookID == bookID) {             
            if (prev == nullptr) {               
                hashTable.buckets[index] = cur->next; 
            } else {
                prev->next = cur->next;          
            }
            return;                              
        }
        prev = cur;                              
        cur  = cur->next;                        
    }
    // If we reach here the bookID was not in the table (silent fail)
}
 

// ======================== 6.LINKED LIST OPERATIONS ========================

// --- Append a new BookNode to the end of the Linked List ---
void linkedListAppend(BookNode* newNode) {
    newNode->next = nullptr;          
    if (headBook == nullptr) {        
        headBook = newNode;           
    }
 
    BookNode* cur = headBook;         
    while (cur->next != nullptr) {    
        cur = cur->next;
    }
    cur->next = newNode;             
}
 
// --- Remove a BookNode from the Linked List by bookID ---
void linkedListRemove(int bookID) {
    BookNode* cur  = headBook;        
    BookNode* prev = nullptr;         
 
    while (cur != nullptr) {         
        if (cur->bookID == bookID) {  
            if (prev == nullptr) {   
                headBook = cur->next; 
            } else {
                prev->next = cur->next; 
            }
            
            return;
        }
        prev = cur;
        cur  = cur->next;
    }
}
 

// ========================== 7.QUEUE OPERATIONS (Waiting List per Book) ==========================

// --- Initialise all queues ---
void initQueues() {
    for (int i = 0; i < MAX_BOOKS; i++) {  // For every possible queue slot
        waitingQueues[i].front = nullptr;   // Queue is empty
        waitingQueues[i].rear  = nullptr;
        waitingQueues[i].size  = 0;
    }
}
 
// --- Enqueue a member into a book's waiting queue ---
void enqueue(int bookSlot, int memberID, string memberName) {
    // Create a new node on the heap
    QueueNode* newNode  = new QueueNode();
    newNode->memberID   = memberID;
    newNode->memberName = memberName;
    newNode->next       = nullptr;          
 
    if (waitingQueues[bookSlot].rear == nullptr) {  
        waitingQueues[bookSlot].front = newNode;     
        waitingQueues[bookSlot].rear  = newNode;
    } else {                                         
        waitingQueues[bookSlot].rear->next = newNode; \
        waitingQueues[bookSlot].rear       = newNode; 
    }
    waitingQueues[bookSlot].size++;          // Increment count
}
 
// --- Dequeue — remove and return the FRONT member ---
// Returns member ID of the dequeued person, or -1 if queue was empty.
int dequeue(int bookSlot) {
    if (waitingQueues[bookSlot].front == nullptr) {  
        return -1;
    }
 
    QueueNode* temp = waitingQueues[bookSlot].front;  
    int membID      = temp->memberID;                 
 
    waitingQueues[bookSlot].front = temp->next;       
    if (waitingQueues[bookSlot].front == nullptr) {   
        waitingQueues[bookSlot].rear = nullptr;        
    }
 
    delete temp;                                       
    waitingQueues[bookSlot].size--;                   
    return membID;                                    
}
 
// --- View waiting list for a book (non-destructive) ---
void viewWaitingList(int bookID) {
    int bookSlot = bookID % MAX_BOOKS;                // Map book ID to array index
    Queue& q     = waitingQueues[bookSlot];           // Reference to the queue
 
    if (q.size == 0) {
        cout << "  No one is waiting for this book.\n";
        return;
    }
 
    cout << "  Waiting list (" << q.size << " people):\n";
    QueueNode* cur = q.front;        // Start from front (oldest request)
    int pos = 1;                     
    while (cur != nullptr) {         
        cout << "  " << pos << ". Member ID: " << cur->memberID
             << " | Name: " << cur->memberName << "\n";
        cur = cur->next;             // Move to next waiting person
        pos++;
    }
}
 
// ========================= 8.TACK OPERATIONS (Undo History) =========================
// --- Initialise Stack ---
void initStack() {
    undoStack.top = -1;    // -1 means the stack is empty
}
 
// --- Push an action onto the Stack ---
void stackPush(UndoAction action) {
    if (undoStack.top >= STACK_SIZE - 1) {  // Stack is full
        cout << "  [Undo stack full — oldest action discarded]\n";
        return;
    }
    undoStack.top++;                         // Move top pointer up
    undoStack.data[undoStack.top] = action;  // Store the action
}
 
// --- Pop an action from the Stack --- O(1)
UndoAction stackPop() {
    UndoAction empty;                        // Default "empty" action
    empty.actionType = "NONE";
    empty.bookID     = -1;
    empty.memberID   = -1;
 
    if (undoStack.top == -1) {              // Stack is empty
        return empty;
    }
 
    UndoAction topAction = undoStack.data[undoStack.top];  // Get top action
    undoStack.top--;                                        
    return topAction;                                       // Return the action    
}
 
// --- Peek at top without removing ---
bool stackIsEmpty() {
    return undoStack.top == -1;  // True if nothing has been pushed yet
}
 

// ====================== 9.MEMBER OPERATIONS ========================

// --- Register a new Member ---
void registerMember() {
    if (memberCount >= MAX_MEMBERS) {    // Array is full
        cout << "  Cannot register more members (limit reached).\n";
        return;
    }
 
    int    id;
    string name;
    cout << "  Enter Member ID   : "; cin >> id;    
    cin.ignore();                                    
    cout << "  Enter Member Name : "; getline(cin, name); 
 
    // Check for duplicate member ID
    for (int i = 0; i < memberCount; i++) {
        if (members[i].memberID == id && members[i].isActive) {
            cout << "  Member ID already exists!\n";
            return;
        }
    }
 
    // Store member in the next available slot
    members[memberCount].memberID = id;
    members[memberCount].name     = name;
    members[memberCount].isActive = true;
    memberCount++;                                   // Increment total member count
 
    cout << "  Member \"" << name << "\" registered with ID " << id << ".\n";
}
 
// --- Find a member by ID — returns index in the array or -1 ---
int findMember(int memberID) {
    for (int i = 0; i < memberCount; i++) {         // Linear scan
        if (members[i].memberID == memberID && members[i].isActive) {
            return i;                                
        }
    }
    return -1;                                       // Not found
}
 

// ======================== 10.BOOK OPERATIONS ========================

// --- Add a Book ---
void addBook() {
    int    id;
    string title, author, category;
 
    cout << "  Enter Book ID     : "; cin >> id;
    cin.ignore();
    cout << "  Enter Title       : "; getline(cin, title);
    cout << "  Enter Author      : "; getline(cin, author);
    cout << "  Enter Category    : "; getline(cin, category);
 
    // Check duplicate in Hash Table — O(1) average
    if (hashSearch(id) != nullptr) {
        cout << "  A book with ID " << id << " already exists!\n";
        return;
    }
 
    // Allocate a new BookNode on the heap
    BookNode* newBook      = new BookNode();
    newBook->bookID        = id;
    newBook->title         = title;
    newBook->author        = author;
    newBook->category      = category;
    newBook->isAvailable   = true;    // Newly added book is on the shelf
    newBook->borrowerMemberID = -1;   // No one is borrowing it yet
    newBook->next          = nullptr;
 
    linkedListAppend(newBook);        // Add to master Linked List
    hashInsert(newBook);              // Index in Hash Table for fast lookup
 
    // Record ADD action in Undo Stack
    UndoAction action;
    action.actionType  = "ADD";
    action.bookID      = id;
    action.bookTitle   = title;
    action.bookAuthor  = author;
    action.bookCategory= category;
    action.memberID    = -1;          // No member involved in ADD
    stackPush(action);                // Push onto undo stack
 
    cout << "  Book \"" << title << "\" added with ID " << id << ".\n";
}
 
// --- Remove a Book (by Librarian) ---
void removeBook() {
    int id;
    cout << "  Enter Book ID to remove: "; cin >> id;
 
    BookNode* book = hashSearch(id);  // O(1) lookup
    if (book == nullptr) {
        cout << "  Book not found!\n";
        return;
    }
    if (!book->isAvailable) {
        cout << "  Cannot remove a borrowed book. It must be returned first.\n";
        return;
    }
 
    // Record DELETE action in Undo Stack BEFORE removing
    UndoAction action;
    action.actionType   = "DELETE";
    action.bookID       = id;
    action.bookTitle    = book->title;
    action.bookAuthor   = book->author;
    action.bookCategory = book->category;
    action.memberID     = -1;
    stackPush(action);
 
    hashRemove(id);          // Remove from Hash Table
    linkedListRemove(id);    // Remove from master Linked List
 
    cout << "  Book ID " << id << " removed.\n";
}
 
// --- Search a Book ---
void searchBook() {
    int choice;
    cout << "  Search by: 1. Book ID   2. Title\n  Choice: "; cin >> choice;
 
    if (choice == 1) {
        // ---- By ID: uses Hash Table → O(1) average ----
        int id;
        cout << "  Enter Book ID: "; cin >> id;
        BookNode* book = hashSearch(id);  // Fast lookup
 
        if (book == nullptr) {
            cout << "  Book not found.\n";
        } else {
            int slot = id % MAX_BOOKS;
            cout << "  ---------------------------\n";
            cout << "  ID       : " << book->bookID     << "\n";
            cout << "  Title    : " << book->title       << "\n";
            cout << "  Author   : " << book->author      << "\n";
            cout << "  Category : " << book->category    << "\n";
            cout << "  Status   : " << (book->isAvailable ? "Available" : "Borrowed") << "\n";
            if (!book->isAvailable) {
                cout << "  Borrower : Member ID " << book->borrowerMemberID << "\n";
            }
            cout << "  Waiting  : " << waitingQueues[slot].size << " person(s)\n";
            cout << "  ---------------------------\n";
        }
 
    } else if (choice == 2) {
        // ---- By Title: linear scan of Linked List → O(n) ----
        string query;
        cin.ignore();
        cout << "  Enter Title (or part of it): "; getline(cin, query);
 
        BookNode* cur   = headBook;     // Start from head of the list
        bool      found = false;
 
        while (cur != nullptr) {        // Traverse the entire list
            // Check if the query string appears anywhere in the title
            if (cur->title.find(query) != string::npos) {
                found = true;
                cout << "  [ID: " << cur->bookID << "] "
                     << cur->title << " by " << cur->author
                     << " — " << (cur->isAvailable ? "Available" : "Borrowed") << "\n";
            }
            cur = cur->next;            // Move to next book
        }
 
        if (!found) cout << "  No books found matching \"" << query << "\".\n";
    }
}
 
// ---  Display ALL Books (traverse Linked List) ---
void displayAllBooks() {
    if (headBook == nullptr) {       // List is empty
        cout << "  No books in the library.\n";
        return;
    }
 
    cout << "  ===== ALL BOOKS =====\n";
    BookNode* cur = headBook;        // Start from head
    int count = 1;
 
    while (cur != nullptr) {         // Visit every node
        cout << "  " << count++ << ". [ID: " << cur->bookID << "] "
             << cur->title << " | " << cur->author
             << " | " << (cur->isAvailable ? "AVAILABLE" : "BORROWED") << "\n";
        cur = cur->next;             // Advance pointer
    }
    cout << "  =====================\n";
}
 
// ======================== 11.BORROW / RETURN OPERATIONS =========================

// --- Borrow a Book ---
void borrowBook() {
    int memberID, bookID;
    cout << "  Enter Member ID : "; cin >> memberID;
    cout << "  Enter Book ID   : "; cin >> bookID;
 
    // Validate member
    int mIdx = findMember(memberID);
    if (mIdx == -1) {
        cout << "  Member not found! Please register first.\n";
        return;
    }
 
    // Validate book (O(1) hash lookup)
    BookNode* book = hashSearch(bookID);
    if (book == nullptr) {
        cout << "  Book not found!\n";
        return;
    }
 
    int slot = bookID % MAX_BOOKS;   // Queue array index for this book
 
    if (book->isAvailable) {
        // Book is on the shelf — issue it directly
        book->isAvailable      = false;          // Mark as borrowed
        book->borrowerMemberID = memberID;       // Record who borrowed it
 
        // Record BORROW in Undo Stack
        UndoAction action;
        action.actionType  = "BORROW";
        action.bookID      = bookID;
        action.bookTitle   = book->title;
        action.bookAuthor  = book->author;
        action.bookCategory= book->category;
        action.memberID    = memberID;
        stackPush(action);
 
        cout << "  Book \"" << book->title << "\" issued to "
             << members[mIdx].name << ".\n";
    } else {
        // Book is NOT available — add member to the waiting Queue (FIFO)
        enqueue(slot, memberID, members[mIdx].name);
        cout << "  Book is currently borrowed. "
             << members[mIdx].name << " added to waiting list (position "
             << waitingQueues[slot].size << ").\n";
    }
}
 
// --- Return a Book ---
void returnBook() {
    int bookID;
    cout << "  Enter Book ID to return: "; cin >> bookID;
 
    BookNode* book = hashSearch(bookID);  // O(1) lookup
    if (book == nullptr) {
        cout << "  Book not found!\n";
        return;
    }
    if (book->isAvailable) {
        cout << "  This book was not borrowed.\n";
        return;
    }
 
    int slot = bookID % MAX_BOOKS;    // Queue slot index
 
    // Record RETURN in Undo Stack
    UndoAction action;
    action.actionType  = "RETURN";
    action.bookID      = bookID;
    action.bookTitle   = book->title;
    action.bookAuthor  = book->author;
    action.bookCategory= book->category;
    action.memberID    = book->borrowerMemberID;  // Who was holding it
    stackPush(action);
 
    book->borrowerMemberID = -1;          // Clear current borrower
 
    // Check waiting Queue
    if (waitingQueues[slot].size > 0) {
        // Auto-issue to next waiting member (FIFO)
        int nextMembID = dequeue(slot);   // Remove front of queue
        book->isAvailable      = false;   // Book stays "Borrowed"
        book->borrowerMemberID = nextMembID;
 
        // Display name
        int mIdx = findMember(nextMembID);
        string mName = (mIdx != -1) ? members[mIdx].name : "Unknown";
        cout << "  Book returned. Auto-issued to waiting member: "
             << mName << " (ID " << nextMembID << ").\n";
    } else {
        // No one waiting — put the book back on shelf
        book->isAvailable = true;
        cout << "  Book \"" << book->title << "\" is now available on the shelf.\n";
    }
}
 
// ======================12.RESERVE (alias for enqueue when unavailable) ======================

void reserveBook() {
    int memberID, bookID;
    cout << "  Enter Member ID : "; cin >> memberID;
    cout << "  Enter Book ID   : "; cin >> bookID;
 
    int mIdx = findMember(memberID);
    if (mIdx == -1) { cout << "  Member not found!\n"; return; }
 
    BookNode* book = hashSearch(bookID);
    if (book == nullptr) { cout << "  Book not found!\n"; return; }
 
    if (book->isAvailable) {
        cout << "  Book is currently available — you can borrow it directly.\n";
        return;
    }
 
    int slot = bookID % MAX_BOOKS;
    enqueue(slot, memberID, members[mIdx].name);   // Add to the back of queue
    cout << "  " << members[mIdx].name
         << " reserved book \"" << book->title
         << "\". Queue position: " << waitingQueues[slot].size << ".\n";
}
 
// ========================= 13.UNDO LAST OPERATION ===========================
 
void undoLastOperation() {
    if (stackIsEmpty()) {
        cout << "  Nothing to undo.\n";
        return;
    }
 
    UndoAction last = stackPop();  // Pop the most recent action (LIFO)
 
    cout << "  Undoing: " << last.actionType
         << " on Book ID " << last.bookID << " (\"" << last.bookTitle << "\")\n";
 
    if (last.actionType == "ADD") {
        // Reverse ADD → delete the book
        hashRemove(last.bookID);
        linkedListRemove(last.bookID);
        cout << "  Book \"" << last.bookTitle << "\" removed (ADD undone).\n";
 
    } else if (last.actionType == "DELETE") {
        // Reverse DELETE → re-create the book
        if (hashSearch(last.bookID) == nullptr) {  // Make sure it doesn't exist yet
            BookNode* restored      = new BookNode();
            restored->bookID        = last.bookID;
            restored->title         = last.bookTitle;
            restored->author        = last.bookAuthor;
            restored->category      = last.bookCategory;
            restored->isAvailable   = true;    // Restored books start available
            restored->borrowerMemberID = -1;
            restored->next          = nullptr;
            linkedListAppend(restored);
            hashInsert(restored);
            cout << "  Book \"" << last.bookTitle << "\" restored (DELETE undone).\n";
        }
 
    } else if (last.actionType == "BORROW") {
        // Reverse BORROW → mark book as returned
        BookNode* book = hashSearch(last.bookID);
        if (book != nullptr) {
            book->isAvailable      = true;
            book->borrowerMemberID = -1;
            cout << "  Borrow undone. Book \"" << last.bookTitle << "\" marked Available.\n";
        }
 
    } else if (last.actionType == "RETURN") {
        // Reverse RETURN → mark book as borrowed again by original member
        BookNode* book = hashSearch(last.bookID);
        if (book != nullptr) {
            book->isAvailable      = false;
            book->borrowerMemberID = last.memberID;
            cout << "  Return undone. Book re-borrowed by Member ID "
                 << last.memberID << ".\n";
        }
    }
}
 

// ==================== 14.SORT BOOKS (Merge Sort on Linked List by Title) ====================

// Merge Sort on a Linked List is O(n log n).
// We split the list into two halves, sort each, then merge.

BookNode* findMiddle(BookNode* head) {
    if (head == nullptr) return nullptr;
 
    BookNode* slow = head;        
    BookNode* fast = head->next;  
 
    while (fast != nullptr && fast->next != nullptr) {
        slow = slow->next;        // One step
        fast = fast->next->next;  // Two steps
    }
    return slow;                  
}
 
// Helper: merge two sorted linked lists (sorted by title alphabetically)
BookNode* mergeSorted(BookNode* a, BookNode* b) {
    if (a == nullptr) return b;   // One list is empty, return the other
    if (b == nullptr) return a;
 
    BookNode* result;
 
    if (a->title <= b->title) {               // Compare titles
        result       = a;                    
        result->next = mergeSorted(a->next, b); // Recursively merge rest
    } else {
        result       = b;
        result->next = mergeSorted(a, b->next);
    }
    return result;
}
 
// Main Merge Sort function — returns new sorted head
BookNode* mergeSort(BookNode* head) {
    if (head == nullptr || head->next == nullptr) {
        return head;                // Base case: 0 or 1 element already sorted
    }
 
    BookNode* mid = findMiddle(head);   // Find middle
    BookNode* secondHalf = mid->next;   // Second half starts after middle
    mid->next = nullptr;                // Cut the list into two halves
 
    BookNode* leftSorted  = mergeSort(head);        
    BookNode* rightSorted = mergeSort(secondHalf);  
 
    return mergeSorted(leftSorted, rightSorted);     
}
 
// Wrapper that sorts and re-assigns the global head
void sortBooks() {
    headBook = mergeSort(headBook);   // Sort the master Linked List by title
    cout << "  Books sorted by title :\n";
    displayAllBooks();                 
}
 
//  ================= 15.REPORTS  ==================
// Show all borrowed books (traverse Linked List)
void reportBorrowedBooks() {
    cout << "  ===== BORROWED BOOKS =====\n";
    BookNode* cur = headBook;
    bool found = false;
    while (cur != nullptr) {
        if (!cur->isAvailable) {      // Book is borrowed
            cout << "  [ID: " << cur->bookID << "] " << cur->title
                 << " — Borrower Member ID: " << cur->borrowerMemberID << "\n";
            found = true;
        }
        cur = cur->next;
    }
    if (!found) cout << "  No books currently borrowed.\n";
    cout << "  ==========================\n";
}
 
// Show all available books
void reportAvailableBooks() {
    cout << "  ===== AVAILABLE BOOKS =====\n";
    BookNode* cur = headBook;
    bool found = false;
    while (cur != nullptr) {
        if (cur->isAvailable) {
            cout << "  [ID: " << cur->bookID << "] "
                 << cur->title << " by " << cur->author << "\n";
            found = true;
        }
        cur = cur->next;
    }
    if (!found) cout << "  No books currently available.\n";
    cout << "  ===========================\n";
}
 

//============= 16.SYSTEM INITIALISATION =============================
void initSystem() {
    initHashTable();   // Empty all hash buckets
    initQueues();      // Empty all waiting queues
    initStack();       // Reset undo stack top to -1
    headBook    = nullptr;  // No books yet
    memberCount = 0;        // No members yet
}
 

// ================ 17.MAIN MENU (Console UI) ===================
void showMenu() {
    cout << "\n========================================\n";
    cout << "  LIBRARY MANAGEMENT SYSTEM\n";
    cout << "========================================\n";
    cout << "  1.  Add Book\n";
    cout << "  2.  Remove Book\n";
    cout << "  3.  Search Book\n";
    cout << "  4.  Display All Books\n";
    cout << "  5.  Register Member\n";
    cout << "  6.  Borrow Book\n";
    cout << "  7.  Return Book\n";
    cout << "  8.  Reserve Book\n";
    cout << "  9.  View Waiting List\n";
    cout << "  10. Undo Last Operation\n";
    cout << "  11. Sort Books (by Title)\n";
    cout << "  12. Report Borrowed Books\n";
    cout << "  13. Report Available Books\n";
    cout << "  14. Exit\n";
    cout << "========================================\n";
    cout << "  Choice: ";
}
 

 int main() {
    initSystem();   // Initialise all data structures
 
    int choice;     // Will hold the user's menu selection
 
    do {
        showMenu();            
        cin >> choice;         
 
        switch (choice) {
 
            case 1:  addBook();           break;  // Add a new book
            case 2:  removeBook();        break;  // Remove a book by ID
            case 3:  searchBook();        break;  // Search by ID or title
            case 4:  displayAllBooks();   break;  // Show all books
            case 5:  registerMember();    break;  // Register a student/member
            case 6:  borrowBook();        break;  // Borrow or join queue
            case 7:  returnBook();        break;  // Return and auto-issue
            case 8:  reserveBook();       break;  // Explicitly join waiting queue
            case 9: {                             // View waiting list for a book
                int id;
                cout << "  Enter Book ID: "; cin >> id;
                viewWaitingList(id);
                break;
            }
            case 10: undoLastOperation(); break;  // Undo last recorded action
            case 11: sortBooks();         break;  // Merge Sort by title
            case 12: reportBorrowedBooks();  break; // All borrowed books
            case 13: reportAvailableBooks(); break; // All available books
            case 14: cout << "  Goodbye!\n"; break; // Exit the loop
 
            default: cout << "  Invalid choice. Please enter 1–14.\n"; break;
        }
 
    } while (choice != 14);   // Keep looping until user chooses Exit
 
    return 0;   // Program ends successfully
}
 
 






















