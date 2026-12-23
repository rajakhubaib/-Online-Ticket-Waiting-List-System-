// Online Ticket Waiting List - Persistent DSA Project
// Three approaches:
// 1. Array Queue (circular array)
// 2. Singly Linked Queue
// 3. Deque + Lazy Cancellation Index
//
// Compile: g++ -std=c++17 -O2 online_ticket_waiting_list.cpp -o ticket
// Run:     ./ticket              (Windows: ticket.exe)
//
// Customer data is saved automatically in "customers.txt" in the
// program's current working directory. The waiting list starts EMPTY.
// Enter customer names yourself using menu option 1.

#include <iostream>
#include <vector>
#include <deque>
#include <unordered_set>
#include <string>
#include <limits>
#include <fstream>
#include <sstream>
#include <algorithm>
using namespace std;

struct Customer {
    int ticketId;
    string name;
};

// ============================================================
// APPROACH 1: ARRAY-BASED CIRCULAR QUEUE
// Arrival: O(1) amortized | Cancellation: O(n) | Serve: O(1)
// ============================================================

class ArrayQueue {
private:
    vector<Customer> data;
    size_t frontIndex = 0;
    size_t count = 0;

    void grow() {
        size_t newCapacity = data.empty() ? 5 : data.size() * 2;
        vector<Customer> expanded(newCapacity);
        for (size_t i = 0; i < count; ++i)
            expanded[i] = data[(frontIndex + i) % data.size()];
        data.swap(expanded);
        frontIndex = 0;
    }

public:
    bool arrive(const Customer& customer) {
        if (count == data.size()) grow();
        size_t rearIndex = (frontIndex + count) % data.size();
        data[rearIndex] = customer;
        ++count;
        return true;
    }

    bool cancel(int ticketId) {
        size_t position = count;
        for (size_t i = 0; i < count; ++i) {
            size_t index = (frontIndex + i) % data.size();
            if (data[index].ticketId == ticketId) {
                position = i;
                break;
            }
        }
        if (position == count) return false;

        for (size_t i = position; i + 1 < count; ++i) {
            size_t current = (frontIndex + i) % data.size();
            size_t next = (frontIndex + i + 1) % data.size();
            data[current] = data[next];
        }
        --count;
        return true;
    }

    bool serve(Customer& servedCustomer) {
        if (count == 0) return false;
        servedCustomer = data[frontIndex];
        frontIndex = (frontIndex + 1) % data.size();
        --count;
        if (count == 0) frontIndex = 0;
        return true;
    }

    void display() const {
        cout << "\n--- ARRAY QUEUE ---\n";
        if (count == 0) {
            cout << "Waiting list is empty.\n";
            return;
        }
        for (size_t i = 0; i < count; ++i) {
            size_t index = (frontIndex + i) % data.size();
            cout << i + 1 << ". Ticket " << data[index].ticketId
                 << " - " << data[index].name << '\n';
        }
    }
};

// ============================================================
// APPROACH 2: SINGLY LINKED QUEUE
// Arrival: O(1) | Cancellation: O(n) | Serve: O(1)
// ============================================================

class LinkedQueue {
private:
    struct Node {
        Customer customer;
        Node* next;
        explicit Node(const Customer& c) : customer(c), next(nullptr) {}
    };

    Node* frontNode = nullptr;
    Node* rearNode = nullptr;

public:
    LinkedQueue() = default;
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    ~LinkedQueue() {
        while (frontNode != nullptr) {
            Node* oldNode = frontNode;
            frontNode = frontNode->next;
            delete oldNode;
        }
    }

    bool arrive(const Customer& customer) {
        Node* newNode = new Node(customer);
        if (rearNode == nullptr) frontNode = rearNode = newNode;
        else {
            rearNode->next = newNode;
            rearNode = newNode;
        }
        return true;
    }

    bool cancel(int ticketId) {
        Node* current = frontNode;
        Node* previous = nullptr;
        while (current != nullptr) {
            if (current->customer.ticketId == ticketId) {
                if (previous == nullptr) frontNode = current->next;
                else previous->next = current->next;
                if (current == rearNode) rearNode = previous;
                delete current;
                return true;
            }
            previous = current;
            current = current->next;
        }
        return false;
    }

    bool serve(Customer& servedCustomer) {
        if (frontNode == nullptr) return false;
        Node* oldFront = frontNode;
        servedCustomer = oldFront->customer;
        frontNode = frontNode->next;
        if (frontNode == nullptr) rearNode = nullptr;
        delete oldFront;
        return true;
    }

    void display() const {
        cout << "\n--- LINKED QUEUE ---\n";
        if (frontNode == nullptr) {
            cout << "Waiting list is empty.\n";
            return;
        }
        Node* current = frontNode;
        int position = 1;
        while (current != nullptr) {
            cout << position++ << ". Ticket " << current->customer.ticketId
                 << " - " << current->customer.name << '\n';
            current = current->next;
        }
    }
};

// ============================================================
// APPROACH 3: DEQUE + LAZY CANCELLATION INDEX
// Arrival: O(1) average | Cancellation: O(1) average
// Serve: O(1) amortized
// ============================================================

class DequeLazyQueue {
private:
    deque<Customer> data;
    unordered_set<int> activeIds;
    unordered_set<int> cancelledIds;

public:
    bool arrive(const Customer& customer) {
        if (activeIds.count(customer.ticketId) ||
            cancelledIds.count(customer.ticketId)) return false;
        data.push_back(customer);
        activeIds.insert(customer.ticketId);
        return true;
    }

    bool cancel(int ticketId) {
        if (activeIds.erase(ticketId) == 0) return false;
        cancelledIds.insert(ticketId);
        return true;
    }

    bool serve(Customer& servedCustomer) {
        while (!data.empty() &&
               cancelledIds.count(data.front().ticketId)) {
            cancelledIds.erase(data.front().ticketId);
            data.pop_front();
        }
        if (data.empty()) return false;
        servedCustomer = data.front();
        activeIds.erase(servedCustomer.ticketId);
        data.pop_front();
        return true;
    }

    void display() const {
        cout << "\n--- DEQUE + LAZY CANCELLATION ---\n";
        bool found = false;
        int position = 1;
        for (const Customer& customer : data) {
            if (cancelledIds.count(customer.ticketId)) continue;
            cout << position++ << ". Ticket " << customer.ticketId
                 << " - " << customer.name << '\n';
            found = true;
        }
        if (!found) cout << "Waiting list is empty.\n";
    }
};

// The master list contains only customers who are still waiting.
// It is used to save the current queue to the data file.
const string DATA_FILE = "customers.txt";

bool saveCustomers(const vector<Customer>& customers) {
    ofstream file(DATA_FILE);
    if (!file) {
        cerr << "\nERROR: Could not save data to " << DATA_FILE << ".\n";
        return false;
    }
    file << "# TicketID|CustomerName - automatically saved waiting list\n";
    for (const Customer& c : customers)
        file << c.ticketId << '|' << c.name << '\n';
    return true;
}

vector<Customer> loadCustomers() {
    vector<Customer> customers;
    ifstream file(DATA_FILE);

    // First run: start empty. The user enters names manually using option 1.
    if (!file) {
        cout << "\nNo saved customer file found. Starting with an empty waiting list.\n";
        return customers;
    }

    string line;
    while (getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        size_t separator = line.find('|');
        if (separator == string::npos) continue;

        try {
            int id = stoi(line.substr(0, separator));
            string name = line.substr(separator + 1);
            if (!name.empty()) customers.push_back({id, name});
        } catch (...) {
            // Ignore malformed records instead of stopping the program.
        }
    }

    cout << "\nLoaded " << customers.size()
         << " saved waiting customer(s) from " << DATA_FILE << ".\n";
    return customers;
}

int readInteger(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) return value;
        if (cin.eof()) return -1;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter a number.\n";
    }
}

int main() {
    ArrayQueue arrayQueue;
    LinkedQueue linkedQueue;
    DequeLazyQueue dequeQueue;

    // Load saved customers and place the same records into all approaches.
    vector<Customer> waitingCustomers = loadCustomers();
    int nextTicketId = 101;

    for (const Customer& customer : waitingCustomers) {
        arrayQueue.arrive(customer);
        linkedQueue.arrive(customer);
        dequeQueue.arrive(customer);
        nextTicketId = max(nextTicketId, customer.ticketId + 1);
    }

    while (true) {
        cout << "\n=================================\n";
        cout << "   ONLINE TICKET WAITING LIST\n";
        cout << "=================================\n";
        cout << "1. Add New Customer\n";
        cout << "2. Cancel Ticket\n";
        cout << "3. Serve Next Customer\n";
        cout << "4. Display Waiting List\n";
        cout << "5. Compare All Three Methods\n";
        cout << "6. Exit\n";

        int choice = readInteger("\nEnter Your Choice: ");
        if (choice == -1 || choice == 6) {
            saveCustomers(waitingCustomers);
            cout << "\nData saved. Thank you for using the system. Goodbye!\n";
            break;
        }

        if (choice == 1) {
            Customer customer;
            customer.ticketId = nextTicketId++;
            cout << "Enter Customer Name: ";
            cin >> ws;
            getline(cin, customer.name);

            if (customer.name.empty()) {
                cout << "\nName cannot be empty. Customer was not added.\n";
                --nextTicketId;
                continue;
            }

            arrayQueue.arrive(customer);
            linkedQueue.arrive(customer);
            dequeQueue.arrive(customer);
            waitingCustomers.push_back(customer);
            saveCustomers(waitingCustomers);

            cout << "\nCustomer added and saved successfully!\n";
            cout << "Ticket Number: " << customer.ticketId << '\n';
            cout << "Customer Name: " << customer.name << '\n';
        }
        else if (choice == 2) {
            int ticketId = readInteger("Enter Ticket Number to Cancel: ");
            if (ticketId == -1) break;

            bool arrayResult = arrayQueue.cancel(ticketId);
            bool linkedResult = linkedQueue.cancel(ticketId);
            bool dequeResult = dequeQueue.cancel(ticketId);

            if (arrayResult && linkedResult && dequeResult) {
                waitingCustomers.erase(
                    remove_if(waitingCustomers.begin(), waitingCustomers.end(),
                        [ticketId](const Customer& c) {
                            return c.ticketId == ticketId;
                        }),
                    waitingCustomers.end()
                );
                saveCustomers(waitingCustomers);
                cout << "\nTicket " << ticketId
                     << " cancelled and saved in all three methods.\n";
            } else {
                cout << "\nTicket not found or already cancelled/served.\n";
            }
        }
        else if (choice == 3) {
            Customer arrayCustomer{}, linkedCustomer{}, dequeCustomer{};
            bool a = arrayQueue.serve(arrayCustomer);
            bool b = linkedQueue.serve(linkedCustomer);
            bool d = dequeQueue.serve(dequeCustomer);

            if (!a && !b && !d) {
                cout << "\nNo customers are waiting.\n";
            } else if (a && b && d) {
                bool sameOrder =
                    arrayCustomer.ticketId == linkedCustomer.ticketId &&
                    linkedCustomer.ticketId == dequeCustomer.ticketId;

                if (sameOrder) {
                    waitingCustomers.erase(
                        remove_if(waitingCustomers.begin(), waitingCustomers.end(),
                            [&arrayCustomer](const Customer& c) {
                                return c.ticketId == arrayCustomer.ticketId;
                            }),
                        waitingCustomers.end()
                    );
                    saveCustomers(waitingCustomers);
                    cout << "\nNow Serving:\n";
                    cout << "Ticket Number: " << arrayCustomer.ticketId << '\n';
                    cout << "Customer Name: " << arrayCustomer.name << '\n';
                    cout << "FIFO Order Verification: PASSED\n";
                    cout << "Updated waiting list saved to " << DATA_FILE << ".\n";
                } else {
                    cout << "\nError: FIFO order mismatch between queues.\n";
                }
            } else {
                cout << "\nError: The three queues are out of sync.\n";
            }
        }
        else if (choice == 4) {
            arrayQueue.display();
            linkedQueue.display();
            dequeQueue.display();
        }
        else if (choice == 5) {
            cout << "\n========== DSA PERFORMANCE COMPARISON ==========\n";
            cout << "Operation       Array Queue   Linked Queue   Deque + Lazy\n";
            cout << "---------------------------------------------------------\n";
            cout << "Arrival         O(1)*         O(1)           O(1) average\n";
            cout << "Cancellation    O(n)          O(n)           O(1) average\n";
            cout << "Serve           O(1)          O(1)           O(1) amortized\n";
            cout << "\nArray Queue:\n";
            cout << "- Circular array; cancellation searches and shifts elements.\n";
            cout << "\nLinked Queue:\n";
            cout << "- Nodes connected through pointers; cancellation searches for a node.\n";
            cout << "\nDeque + Lazy Cancellation:\n";
            cout << "- Hash sets mark cancellations; cancelled entries are skipped at the front.\n";
            cout << "\n* Array arrival is O(1) amortized because resizing can occur.\n";
            cout << "All three methods preserve the same FIFO service order.\n";
            cout << "These are theoretical complexity values, not measured timings.\n";
        }
        else {
            cout << "\nInvalid choice. Please select 1 to 6.\n";
        }
    }
    return 0;
}
