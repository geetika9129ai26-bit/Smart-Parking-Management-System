
#include "splashkit.h"
#include <string>
#include <fstream>
#include <sstream>
using namespace std;
// ==================================================
// 1. CONSTANTS
// ==================================================
const int SCREEN_W = 1200;
const int SCREEN_H = 760;

const int SLOT_COUNT = 720;
const int MAX_VEHICLES = 1440;
const int MAX_COMPLAINTS = 200;

const int SLOTS_PER_ZONE = 120;
const int ZONE_COUNT = 6;

const int HOURLY_RATE = 20;
const int EXTRA_PENALTY = 50;
const int COMPLAINT_PENALTY = 100;

// ==================================================
// 2. STRUCTURES
// ==================================================

struct ParkingSlot
{
    int number;
    bool occupied;
};

struct Vehicle
{
    string registration;
    int slotNumber;
    int permittedMinutes;
    bool active;
    bool waiting;
};

struct Complaint
{
    int id;
    string registration;
    string incident;
    string status;
};

// ==================================================
// 3. GENERIC LINKED LIST - FIFO QUEUE
// ==================================================

template <typename T>
class LinkedList
{
private:
    struct Node
    {
        T data;
        Node *next;

        Node(T value) : data(value), next(nullptr) {}
    };

    Node *head = nullptr;
    Node *tail = nullptr;
    int count = 0;

public:
    ~LinkedList()
    {
        T value;
        while (dequeue(value)) {}
    }

    void enqueue(T value)
    {
        Node *node = new Node(value);

        if (head == nullptr)
            head = tail = node;
        else
        {
            tail->next = node;
            tail = node;
        }

        count++;
    }

    bool dequeue(T &value)
    {
        if (head == nullptr)
            return false;

        Node *temp = head;
        value = temp->data;
        head = head->next;

        if (head == nullptr)
            tail = nullptr;

        delete temp;
        count--;

        return true;
    }

    bool isEmpty()
    {
        return head == nullptr;
    }

    int size()
    {
        return count;
    }
};

// ==================================================
// 4. PARKING MANAGEMENT CLASS
// ==================================================

class ParkingManagement
{
private:
    // Encapsulation: Internal data is private.

    ParkingSlot slots[SLOT_COUNT];
    Vehicle vehicles[MAX_VEHICLES];
    Complaint complaints[MAX_COMPLAINTS];

    LinkedList<int> waitingQueue;

    int vehicleCount = 0;
    int complaintCount = 0;
    int parkingRevenue = 0;
    int complaintRevenue = 0;

public:

    ParkingManagement()
    {
        for (int i = 0; i < SLOT_COUNT; i++)
        {
            slots[i].number = i + 1;
            slots[i].occupied = false;
        }

        loadData();
    }

private:

    // Internal helper functions

    int findSlot()
    {
        for (int i = 0; i < SLOT_COUNT; i++)
        {
            if (!slots[i].occupied)
                return i;
        }

        return -1;
    }

    int findVehicle(string reg)
    {
        for (int i = 0; i < vehicleCount; i++)
        {
            if (vehicles[i].registration == reg &&
                vehicles[i].active)
                return i;
        }

        return -1;
    }

public:

    int occupiedCount()
    {
        int total = 0;

        for (int i = 0; i < SLOT_COUNT; i++)
        {
            if (slots[i].occupied)
                total++;
        }

        return total;
    }

    int availableCount()
    {
        return SLOT_COUNT - occupiedCount();
    }

    // Public getter functions:
    // Controlled access to private data.

    int getWaitingCount()
    {
        return waitingQueue.size();
    }

    int getVehicleCount()
    {
        return vehicleCount;
    }

    int getComplaintCount()
    {
        return complaintCount;
    }

    int getParkingRevenue()
    {
        return parkingRevenue;
    }

    int getComplaintRevenue()
    {
        return complaintRevenue;
    }

    bool isSlotOccupied(int index)
    {
        if (index < 0 || index >= SLOT_COUNT)
            return false;

        return slots[index].occupied;
    }

private:

    // ----------------------------------------------
    // FILE HANDLING - INTERNAL IMPLEMENTATION
    // ----------------------------------------------

    void loadData()
    {
        string line;
        ifstream file("vehicles.txt");

        while (getline(file, line) &&
               vehicleCount < MAX_VEHICLES)
        {
            stringstream ss(line);

            string reg, slot, minutes, active, waiting;

            if (!getline(ss, reg, '|') ||
                !getline(ss, slot, '|') ||
                !getline(ss, minutes, '|') ||
                !getline(ss, active, '|') ||
                !getline(ss, waiting, '|'))
                continue;

            try
            {
                Vehicle v;

                v.registration = reg;
                v.slotNumber = stoi(slot);
                v.permittedMinutes = stoi(minutes);
                v.active = (active == "1");
                v.waiting = (waiting == "1");

                if (v.active && !v.waiting &&
                    (v.slotNumber < 0 ||
                     v.slotNumber >= SLOT_COUNT))
                    continue;

                vehicles[vehicleCount] = v;

                if (v.active && v.waiting)
                {
                    waitingQueue.enqueue(vehicleCount);
                }
                else if (v.active)
                {
                    if (!slots[v.slotNumber].occupied)
                        slots[v.slotNumber].occupied = true;
                    else
                        continue;
                }

                vehicleCount++;
            }
            catch (...)
            {
                continue;
            }
        }

        file.close();

        ifstream cf("complaints.txt");

        while (getline(cf, line) &&
               complaintCount < MAX_COMPLAINTS)
        {
            stringstream ss(line);

            string id, reg, incident, status;

            if (!getline(ss, id, '|') ||
                !getline(ss, reg, '|') ||
                !getline(ss, incident, '|') ||
                !getline(ss, status, '|'))
                continue;

            try
            {
                complaints[complaintCount] =
                {
                    stoi(id), reg, incident, status
                };

                complaintCount++;
            }
            catch (...)
            {
                continue;
            }
        }

        cf.close();

        ifstream rf("revenue.txt");

        if (rf.is_open())
            rf >> parkingRevenue >> complaintRevenue;

        rf.close();
    }

public:

    void saveData()
    {
        ofstream file("vehicles.txt");

        for (int i = 0; i < vehicleCount; i++)
        {
            file << vehicles[i].registration << "|"
                 << vehicles[i].slotNumber << "|"
                 << vehicles[i].permittedMinutes << "|"
                 << vehicles[i].active << "|"
                 << vehicles[i].waiting << endl;
        }

        file.close();

        ofstream cf("complaints.txt");

        for (int i = 0; i < complaintCount; i++)
        {
            cf << complaints[i].id << "|"
               << complaints[i].registration << "|"
               << complaints[i].incident << "|"
               << complaints[i].status << endl;
        }

        cf.close();

        ofstream rf("revenue.txt");

        rf << parkingRevenue << endl
           << complaintRevenue;

        rf.close();
    }

    // ----------------------------------------------
    // VEHICLE ENTRY
    // ----------------------------------------------

    bool vehicleEntry(string reg, int minutes,
                      int &assignedSlot, bool &waiting)
    {
        if (vehicleCount >= MAX_VEHICLES ||
            minutes <= 0 ||
            findVehicle(reg) != -1)
            return false;

        int slot = findSlot();

        vehicles[vehicleCount] =
        {
            reg,
            slot,
            minutes,
            true,
            slot == -1
        };

        if (slot == -1)
        {
            waitingQueue.enqueue(vehicleCount);

            waiting = true;
            assignedSlot = -1;
        }
        else
        {
            slots[slot].occupied = true;

            waiting = false;
            assignedSlot = slot;
        }

        vehicleCount++;
        saveData();

        return true;
    }

    // ----------------------------------------------
    // BILL CALCULATION
    // ----------------------------------------------

    int calculateBill(int actual, int permitted)
    {
        int hours = (actual + 59) / 60;

        if (hours < 1)
            hours = 1;

        int bill = hours * HOURLY_RATE;

        if (actual > permitted)
            bill += EXTRA_PENALTY;

        return bill;
    }

    // ----------------------------------------------
    // VEHICLE EXIT AND QUEUE PROCESSING
    // ----------------------------------------------

    int vehicleExit(string reg, int actual,
                    int &releasedSlot)
    {
        int index = findVehicle(reg);

        if (index == -1 ||
            vehicles[index].waiting ||
            actual <= 0)
            return -1;

        int bill = calculateBill(
            actual,
            vehicles[index].permittedMinutes
        );

        releasedSlot = vehicles[index].slotNumber;

        slots[releasedSlot].occupied = false;

        vehicles[index].active = false;
        vehicles[index].slotNumber = -1;

        parkingRevenue += bill;

        int nextVehicle;

        if (waitingQueue.dequeue(nextVehicle))
        {
            vehicles[nextVehicle].waiting = false;
            vehicles[nextVehicle].slotNumber = releasedSlot;

            slots[releasedSlot].occupied = true;
        }

        saveData();

        return bill;
    }

    // ----------------------------------------------
    // VEHICLE SEARCH
    // ----------------------------------------------

    bool searchVehicle(string reg, int &slot,
                       bool &waiting)
    {
        int index = findVehicle(reg);

        if (index == -1)
            return false;

        slot = vehicles[index].slotNumber;
        waiting = vehicles[index].waiting;

        return true;
    }

    // ----------------------------------------------
    // COMPLAINTS
    // ----------------------------------------------

  bool recordComplaint(string reg, string incident,
                     int &complaintId)
{
    int index = findVehicle(reg);

    if (index == -1 ||
        vehicles[index].waiting ||
        complaintCount >= MAX_COMPLAINTS)
        return false;

    complaintId = complaintCount + 1;

    complaints[complaintCount] =
    {
        complaintId,
        reg,
        incident,
        "Pending"
    };

    complaintCount++;

    saveData();

    return true;
}

    bool reviewComplaint(int id, bool approve)
    {
        for (int i = 0; i < complaintCount; i++)
        {
            if (complaints[i].id == id &&
                complaints[i].status == "Pending")
            {
                complaints[i].status =
                    approve ? "Resolved" : "Rejected";

                if (approve)
                    complaintRevenue += COMPLAINT_PENALTY;

                saveData();

                return true;
            }
        }

        return false;
    }
};

// ==================================================
// 5. SCREEN VARIABLES
// ==================================================

ParkingManagement parking;

enum Screen
{
    WELCOME,
    MENU,
    FORM,
    REPORT
};

Screen currentScreen = WELCOME;

int selectedZone = 0;
int selectedOption = 0;
int reportType = 6;
int formStage = 0;

string inputOne = "";
string inputTwo = "";

string statusMessage = "Welcome to Smart Parking!";

bool running = true;

key_code menuKeys[8] =
{
    NUM_1_KEY, NUM_2_KEY, NUM_3_KEY, NUM_4_KEY,
    NUM_5_KEY, NUM_6_KEY, NUM_7_KEY, NUM_8_KEY
};


// ==================================================
// 6. COLOURS
// ==================================================

color darkBlue = rgb_color(14, 27, 43);
color panelBlue = rgb_color(27, 48, 70);
color cardBlue = rgb_color(37, 65, 89);
color lightBlue = rgb_color(75, 145, 190);
color green = rgb_color(45, 175, 105);
color red = rgb_color(205, 75, 75);
color blue = rgb_color(65, 135, 220);
color yellow = rgb_color(245, 190, 65);
color lightText = rgb_color(195, 210, 225);
color teal = rgb_color(90, 215, 185);


// ==================================================
// 7. DRAWING HELPERS
// ==================================================

void textAt(string message, color c,
            int x, int y, int size = 18)
{
    draw_text(message, c, "Arial", size, x, y);
}


bool insideBox(int x, int y, int w, int h)
{
    return mouse_x() >= x &&
           mouse_x() <= x + w &&
           mouse_y() >= y &&
           mouse_y() <= y + h;
}


void drawPanel(color fill, color outline,
               int x, int y, int w, int h)
{
    fill_rectangle(fill, x, y, w, h);
    draw_rectangle(outline, x, y, w, h);
}


void drawButton(string label, int x, int y,
                int w, int h, color c)
{
    fill_rectangle(
        insideBox(x, y, w, h) ? lightBlue : c,
        x, y, w, h
    );

    draw_rectangle(COLOR_WHITE, x, y, w, h);

    textAt(label, COLOR_WHITE, x + 12, y + 9, 17);
}


// ==================================================
// 8. WELCOME SCREEN
// ==================================================

void drawWelcome()
{
    clear_screen(darkBlue);

    fill_rectangle(
        rgb_color(35, 80, 65),
        0, 0, SCREEN_W, SCREEN_H
    );

    drawPanel(darkBlue, teal, 75, 25, 1050, 710);

    fill_rectangle(panelBlue, 76, 26, 1048, 175);

    textAt("SMART PARKING", teal, 375, 48, 42);

    textAt(
        "PARKING MANAGEMENT SYSTEM",
        COLOR_WHITE, 350, 105, 22
    );

    textAt(
        "Manage vehicles, parking spaces and revenue",
        lightText, 350, 145, 17
    );

    textAt("MAIN MENU", yellow, 500, 190, 22);

    string headings[8] =
    {
        "Vehicle Entry",
        "Vehicle Exit",
        "Search Vehicle",
        "Record Complaint",
        "Review Complaint",
        "Parking Slot Report",
        "Revenue Report",
        "Exit Simulator"
    };

    color buttonColors[8] =
    {
        rgb_color(35, 115, 90),
        rgb_color(45, 90, 145),
        rgb_color(45, 90, 145),
        rgb_color(145, 90, 45),
        rgb_color(145, 90, 45),
        rgb_color(35, 115, 90),
        rgb_color(105, 75, 155),
        rgb_color(150, 55, 65)
    };

    for (int i = 0; i < 8; i++)
    {
        int x = 125 + (i % 2) * 485;
        int y = 225 + (i / 2) * 105;

        bool hover = insideBox(x, y, 450, 88);

        drawPanel(
            hover ? rgb_color(65, 115, 145) : buttonColors[i],
            hover ? yellow : lightBlue,
            x, y, 450, 88
        );

        textAt(
            "0" + std::to_string(i + 1),
            yellow, x + 25, y + 15, 15
        );

        textAt(
            headings[i],
            COLOR_WHITE, x + 75, y + 31, 21
        );
    }

    textAt(
        "CLICK A BUTTON OR PRESS KEYS 1 - 8",
        yellow, 400, 665, 18
    );

    textAt(
        "SMART PARKING SIMULATOR",
        lightText, 440, 700, 13
    );
}


// ==================================================
// 9. PARKING DASHBOARD
// ==================================================

void drawHeader()
{
    fill_rectangle(darkBlue, 0, 0, SCREEN_W, 115);

    textAt("SMART PARKING", teal, 25, 10, 26);

    textAt(
        "MANAGEMENT DASHBOARD",
        lightText, 25, 47, 13
    );

    string labels[4] =
    {
        "TOTAL SLOTS",
        "OCCUPIED",
        "AVAILABLE",
        "WAITING"
    };

    string values[4] =
    {
        "720",
        std::to_string(parking.occupiedCount()),
        std::to_string(parking.availableCount()),
        std::to_string(parking.getWaitingCount())
    };

    color colours[4] =
    {
        blue, red, green, yellow
    };

    for (int i = 0; i < 4; i++)
    {
        int x = 350 + i * 205;

        drawPanel(panelBlue, colours[i], x, 12, 185, 85);

        textAt(labels[i], lightText, x + 12, 21, 13);

        textAt(
            values[i],
            COLOR_WHITE, x + 12, 46, 27
        );
    }
}


void drawParkingLot()
{
    fill_rectangle(
        rgb_color(45, 112, 76),
        0, 115, SCREEN_W, 645
    );

    textAt(
        "PARKING ZONE " + string(1, char('A' + selectedZone)),
        COLOR_WHITE, 35, 125, 23
    );

    int firstSlot = selectedZone * SLOTS_PER_ZONE;

    for (int i = 0; i < SLOTS_PER_ZONE; i++)
    {
        int actual = firstSlot + i;

        int x = 35 + (i % 10) * 76;
        int y = 175 + (i / 10) * 36;

        color bay = parking.isSlotOccupied(actual)
                    ? red : green;

        drawPanel(bay, COLOR_WHITE, x, y, 68, 29);

        textAt(
            std::to_string(actual + 1),
            COLOR_WHITE, x + 20, y + 8, 11
        );
    }

    drawPanel(panelBlue, teal, 815, 145, 355, 140);

    textAt("WAITING QUEUE", yellow, 835, 160, 21);

    textAt(
        "Vehicles waiting: " +
        std::to_string(parking.getWaitingCount()),
        COLOR_WHITE, 835, 200, 17
    );

    textAt(
        "FIFO: First In, First Out",
        lightText, 835, 235, 15
    );

    textAt(
        "SELECT PARKING ZONE",
        COLOR_WHITE, 835, 305, 19
    );

    for (int i = 0; i < ZONE_COUNT; i++)
    {
        int x = 835 + (i % 3) * 105;
        int y = 340 + (i / 3) * 48;

        drawButton(
            string(1, char('A' + i)),
            x, y, 85, 35,
            selectedZone == i ? yellow : blue
        );
    }

    drawPanel(panelBlue, teal, 815, 450, 355, 275);

    textAt("QUICK ACTIONS", teal, 835, 462, 20);

    string options[8] =
    {
        "1. Vehicle Entry",
        "2. Vehicle Exit",
        "3. Search Vehicle",
        "4. Record Complaint",
        "5. Review Complaint",
        "6. Parking Slot Report",
        "7. Revenue Report",
        "8. Exit Simulator"
    };

    for (int i = 0; i < 8; i++)
    {
        int y = 492 + i * 27;

        drawButton(
            options[i],
            830, y - 2, 320, 25,
            cardBlue
        );
    }

    fill_rectangle(darkBlue, 20, 710, 770, 35);

    textAt(
        statusMessage,
        yellow, 30, 718, 14
    );

    textAt(
        "M: MAIN MENU",
        COLOR_WHITE, 990, 735, 12
    );
}


// ==================================================
// 10. MENU NAVIGATION
// ==================================================

void openForm(int option)
{
    selectedOption = option;

    formStage = 0;

    inputOne = "";
    inputTwo = "";

    currentScreen = FORM;
}


void selectMenuOption(int option)
{
    if (option >= 1 && option <= 5)
    {
        openForm(option);
    }
    else if (option == 6 || option == 7)
    {
        reportType = option;

        currentScreen = REPORT;
    }
    else if (option == 8)
    {
        parking.saveData();

        running = false;
    }
}


// ==================================================
// 11. FORM SCREEN
// ==================================================

void drawForm()
{
    clear_screen(darkBlue);

    drawHeader();

    drawPanel(panelBlue, teal, 160, 130, 880, 510);

    string heading = "ENTER DETAILS";

    string firstLabel = "Vehicle Registration:";
    string secondLabel = "";

    if (selectedOption == 1)
    {
        heading = "VEHICLE ENTRY";
        secondLabel = "Permitted Minutes:";
    }
    else if (selectedOption == 2)
    {
        heading = "VEHICLE EXIT";
        secondLabel = "Actual Parking Minutes:";
    }
    else if (selectedOption == 3)
    {
        heading = "SEARCH VEHICLE";
    }
    else if (selectedOption == 4)
    {
        heading = "RECORD COMPLAINT";
        secondLabel = "Incident (Enter Number):";
    }
    else
    {
        heading = "REVIEW COMPLAINT";
        firstLabel = "Complaint ID:";
        secondLabel = "Decision (YES / NO):";
    }

    textAt(heading, teal, 430, 165, 30);

    textAt(
        firstLabel,
        COLOR_WHITE, 260, 250, 20
    );

    fill_rectangle(COLOR_WHITE, 260, 285, 680, 48);

    textAt(
        inputOne,
        COLOR_BLACK, 275, 298, 21
    );

    if (selectedOption != 3)
    {
        int labelY = selectedOption == 4 ? 400 : 370;
        int boxY = selectedOption == 4 ? 435 : 405;
        int textY = selectedOption == 4 ? 448 : 418;

        if (selectedOption == 4)
        {
            textAt("1. Littering", yellow, 260, 365, 17);
            textAt("2. Spitting", yellow, 460, 365, 17);
            textAt("3. Car Damage", yellow, 660, 365, 17);
        }

        textAt(
            secondLabel,
            COLOR_WHITE, 260, labelY, 18
        );

        fill_rectangle(
            COLOR_WHITE, 260, boxY, 680, 48
        );

        textAt(
            inputTwo,
            COLOR_BLACK, 275, textY, 21
        );
    }

    textAt(
        "ENTER: Continue / Submit",
        yellow, 350, 510, 18
    );

    textAt(
        "BACKSPACE: Delete character",
        lightText, 350, 540, 16
    );

    textAt(
        "ESC: Return to parking lot",
        lightText, 350, 570, 16
    );
}


// ==================================================
// 12. KEYBOARD INPUT
// ==================================================

void addCharacters(string &target)
{
    struct KeyChar
    {
        key_code key;
        char value;
    };

    KeyChar keys[] =
    {
        {A_KEY, 'A'}, {B_KEY, 'B'}, {C_KEY, 'C'},
        {D_KEY, 'D'}, {E_KEY, 'E'}, {F_KEY, 'F'},
        {G_KEY, 'G'}, {H_KEY, 'H'}, {I_KEY, 'I'},
        {J_KEY, 'J'}, {K_KEY, 'K'}, {L_KEY, 'L'},
        {M_KEY, 'M'}, {N_KEY, 'N'}, {O_KEY, 'O'},
        {P_KEY, 'P'}, {Q_KEY, 'Q'}, {R_KEY, 'R'},
        {S_KEY, 'S'}, {T_KEY, 'T'}, {U_KEY, 'U'},
        {V_KEY, 'V'}, {W_KEY, 'W'}, {X_KEY, 'X'},
        {Y_KEY, 'Y'}, {Z_KEY, 'Z'},

        {NUM_0_KEY, '0'}, {NUM_1_KEY, '1'},
        {NUM_2_KEY, '2'}, {NUM_3_KEY, '3'},
        {NUM_4_KEY, '4'}, {NUM_5_KEY, '5'},
        {NUM_6_KEY, '6'}, {NUM_7_KEY, '7'},
        {NUM_8_KEY, '8'}, {NUM_9_KEY, '9'}
    };

    if (key_typed(BACKSPACE_KEY) && !target.empty())
    {
        target.pop_back();
    }

    for (int i = 0; i < 36; i++)
    {
        if (key_typed(keys[i].key))
        {
            target += keys[i].value;
        }
    }

    if (key_typed(SPACE_KEY))
    {
        target += ' ';
    }
}


// ==================================================
// 13. FORM SUBMISSION
// ==================================================

void submitForm()
{
    if (inputOne.empty())
    {
        statusMessage = "Please enter the required details.";
        return;
    }

    if (selectedOption == 3)
    {
        int slot;
        bool waiting;

        if (parking.searchVehicle(inputOne, slot, waiting))
        {
            statusMessage = waiting
                ? inputOne + " is waiting in the queue."
                : inputOne + " is in slot " +
                  std::to_string(slot + 1);
        }
        else
        {
            statusMessage = "Vehicle not found.";
        }

        currentScreen = MENU;

        return;
    }

    if (formStage == 0)
    {
        formStage = 1;
        return;
    }

    if (inputTwo.empty())
    {
        statusMessage = "Please enter the second detail.";
        return;
    }

    if (selectedOption == 1 || selectedOption == 2)
    {
        int minutes;

        try
        {
            minutes = stoi(inputTwo);
        }
        catch (...)
        {
            statusMessage = "Enter a valid number.";
            return;
        }

        if (minutes <= 0)
        {
            statusMessage = "Minutes must be greater than zero.";
            return;
        }

        if (selectedOption == 1)
        {
            int slot;
            bool waiting;

            if (!parking.vehicleEntry(
                    inputOne, minutes, slot, waiting))
            {
                statusMessage =
                    "Entry failed. Check registration.";
            }
            else if (waiting)
            {
                statusMessage =
                    inputOne + " added to waiting queue.";
            }
            else
            {
                selectedZone = slot / SLOTS_PER_ZONE;

                statusMessage =
                    inputOne + " parked in slot " +
                    std::to_string(slot + 1);
            }
        }
        else
        {
            int releasedSlot;

            int bill = parking.vehicleExit(
                inputOne, minutes, releasedSlot
            );

            if (bill == -1)
            {
                statusMessage =
                    "Active parked vehicle not found.";
            }
            else
            {
                selectedZone =
                    releasedSlot / SLOTS_PER_ZONE;

                statusMessage =
                    inputOne + " exited. Bill: $" +
                    std::to_string(bill);
            }
        }
    }
    else if (selectedOption == 4)
{
    string incident = "";

    if (inputTwo == "1")
    {
        incident = "Littering";
    }
    else if (inputTwo == "2")
    {
        incident = "Spitting";
    }
    else if (inputTwo == "3")
    {
        incident = "Car Damage";
    }
    else
    {
        statusMessage = "Enter 1, 2 or 3 for incident.";
        return;
    }

    int complaintId;

    if (parking.recordComplaint(inputOne, incident,
                                complaintId))
    {
        statusMessage =
            "Complaint recorded successfully. ID: " +
            std::to_string(complaintId);
    }
    else
    {
        statusMessage =
            "Complaint failed. Check active vehicle or storage.";
    }
}
    else if (selectedOption == 5)
    {
        int id;

        try
        {
            id = stoi(inputOne);
        }
        catch (...)
        {
            statusMessage = "Enter a valid complaint ID.";
            return;
        }

        if (inputTwo != "YES" && inputTwo != "NO")
        {
            statusMessage = "Decision must be YES or NO.";
            return;
        }

        statusMessage =
            parking.reviewComplaint(id, inputTwo == "YES")
            ? "Complaint review completed."
            : "Pending complaint not found.";
    }

    currentScreen = MENU;
}


// ==================================================
// 14. REPORT SCREEN
// ==================================================

void drawReport()
{
    clear_screen(darkBlue);

    drawPanel(panelBlue, teal, 150, 85, 900, 600);

    if (reportType == 6)
    {
        textAt(
            "PARKING SLOT REPORT",
            teal, 380, 120, 32
        );

        textAt(
            "Total Parking Slots: 720",
            COLOR_WHITE, 260, 220, 23
        );

        textAt(
            "Occupied Slots: " +
            std::to_string(parking.occupiedCount()),
            red, 260, 280, 22
        );

        textAt(
            "Available Slots: " +
            std::to_string(parking.availableCount()),
            green, 260, 330, 22
        );

        textAt(
            "Waiting Vehicles: " +
            std::to_string(parking.getWaitingCount()),
            yellow, 260, 380, 22
        );

        textAt(
            "Total Vehicle Records: " +
            std::to_string(parking.getVehicleCount()),
            COLOR_WHITE, 260, 430, 22
        );

        textAt(
            "Total Complaints: " +
            std::to_string(parking.getComplaintCount()),
            COLOR_WHITE, 260, 480, 22
        );
    }
    else
    {
        textAt(
            "REVENUE REPORT",
            teal, 410, 120, 32
        );

        textAt(
            "Parking Revenue: $" +
            std::to_string(parking.getParkingRevenue()),
            green, 270, 235, 23
        );

        textAt(
            "Complaint Penalty Revenue: $" +
            std::to_string(parking.getComplaintRevenue()),
            yellow, 270, 315, 23
        );

        drawPanel(cardBlue, teal, 240, 400, 720, 100);

        textAt(
            "TOTAL REVENUE: $" +
            std::to_string(
                parking.getParkingRevenue() +
                parking.getComplaintRevenue()
            ),
            COLOR_WHITE, 290, 430, 23
        );
    }

    textAt(
        "Press ESC to return to parking lot",
        lightText, 390, 625, 18
    );
}


// ==================================================
// 15. MAIN FUNCTION
// ==================================================

int main()
{
    open_window(
        "Smart Parking Management System",
        SCREEN_W,
        SCREEN_H
    );

    while (
        running &&
        !window_close_requested(
            "Smart Parking Management System"
        )
    )
    {
        process_events();

        // ------------------------------------------
        // WELCOME SCREEN
        // ------------------------------------------

        if (currentScreen == WELCOME)
        {
            drawWelcome();

            for (int i = 0; i < 8; i++)
            {
                if (key_typed(menuKeys[i]))
                {
                    selectMenuOption(i + 1);
                }
            }

            if (mouse_clicked(LEFT_BUTTON))
            {
                for (int i = 0; i < 8; i++)
                {
                    int x = 125 + (i % 2) * 485;
                    int y = 225 + (i / 2) * 105;

                    if (insideBox(x, y, 450, 88))
                    {
                        selectMenuOption(i + 1);
                        break;
                    }
                }
            }
        }

        // ------------------------------------------
        // PARKING DASHBOARD
        // ------------------------------------------

        else if (currentScreen == MENU)
        {
            for (int i = 0; i < 8; i++)
            {
                if (key_typed(menuKeys[i]))
                {
                    selectMenuOption(i + 1);
                }
            }

            if (key_typed(M_KEY))
            {
                currentScreen = WELCOME;
            }

            if (key_typed(A_KEY)) selectedZone = 0;
            if (key_typed(B_KEY)) selectedZone = 1;
            if (key_typed(C_KEY)) selectedZone = 2;
            if (key_typed(D_KEY)) selectedZone = 3;
            if (key_typed(E_KEY)) selectedZone = 4;
            if (key_typed(F_KEY)) selectedZone = 5;

            if (mouse_clicked(LEFT_BUTTON))
            {
                for (int i = 0; i < ZONE_COUNT; i++)
                {
                    int x = 835 + (i % 3) * 105;
                    int y = 340 + (i / 3) * 48;

                    if (insideBox(x, y, 85, 35))
                    {
                        selectedZone = i;
                    }
                }

                for (int i = 0; i < 8; i++)
                {
                    int y = 492 + i * 27;

                    if (insideBox(830, y - 2, 320, 25))
                    {
                        selectMenuOption(i + 1);
                        break;
                    }
                }
            }

            if (currentScreen == MENU)
            {
                drawHeader();
                drawParkingLot();
            }
        }

        // ------------------------------------------
        // INPUT FORMS
        // ------------------------------------------

        else if (currentScreen == FORM)
        {
            if (key_typed(ESCAPE_KEY))
            {
                currentScreen = MENU;
                statusMessage = "Action cancelled.";
            }
            else
            {
                if (formStage == 0)
                {
                    addCharacters(inputOne);
                }
                else
                {
                    addCharacters(inputTwo);
                }

                if (key_typed(RETURN_KEY))
                {
                    submitForm();
                }
            }

            if (currentScreen == FORM)
            {
                drawForm();
            }
        }

        // ------------------------------------------
        // REPORT SCREEN
        // ------------------------------------------

        else if (currentScreen == REPORT)
        {
            drawReport();

            if (key_typed(ESCAPE_KEY))
            {
                currentScreen = MENU;
            }
        }

        refresh_screen(60);
    }

    // Save all records before closing.
    parking.saveData();

    close_all_windows();

    return 0;
}