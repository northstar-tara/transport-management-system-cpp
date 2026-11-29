/* ============================================================================
   Transport Management System V 2.4
   ============================================================================ */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include <cstdlib>
#include <algorithm>
#include <cctype>
#include "json.hpp"

using namespace std;
using json = nlohmann::json;

/* ============================================================================
   GLOBAL UTILITIES
   ============================================================================ */
int getValidInt() {
    int choice;
    while (!(cin >> choice)) {
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid input. Please enter a number: ";
    }
    return choice;
}

string toUpper(string str) {
    transform(str.begin(), str.end(), str.begin(), ::toupper);
    return str;
}

void printIn3Columns(const vector<string>& items) {
    if (items.empty()) {
        cout << "  [NO DATA AVAILABLE]\n";
        return;
    }
    int count = 0;
    for (const string& item : items) {
        cout << left << setw(38) << item; 
        count++;
        if (count % 3 == 0) cout << "\n";
    }
    if (count % 3 != 0) cout << "\n";
}

/* ============================================================================
   HELPDESK & TICKETING SYSTEM 
   ============================================================================ */
namespace SupportSystem {
    enum class TicketType { DRIVER_INCIDENT, PASSENGER_COMPLAINT };
    enum class TicketStatus { OPEN, IN_PROGRESS, RESOLVED };

    inline string typeToString(TicketType t) {
        return (t == TicketType::DRIVER_INCIDENT) ? "Driver Incident" : "Passenger Complaint";
    }

    inline string statusToString(TicketStatus s) {
        switch (s) {
            case TicketStatus::OPEN: return "OPEN";
            case TicketStatus::IN_PROGRESS: return "IN PROGRESS";
            case TicketStatus::RESOLVED: return "RESOLVED";
        }
        return "UNKNOWN";
    }

    struct Ticket {
        int id;
        TicketType type;
        string reporter;     
        string category;     
        string targetRef;    
        string description;  
        string urgency;      
        TicketStatus status;
        string adminNotes;   
        string resolutionMsg;
        bool active = true; 
    };

    class TicketManager {
    private:
        static vector<Ticket> tickets;
        static int nextId;

    public:
        static int createTicket(TicketType type, string reporter, string category, string targetRef, string desc, string urgency) {
            Ticket t;
            t.id = nextId++;
            t.type = type;
            t.reporter = toUpper(move(reporter));
            t.category = move(category);
            t.targetRef = toUpper(move(targetRef));
            t.description = move(desc);
            t.urgency = toUpper(move(urgency));
            t.status = TicketStatus::OPEN;
            t.adminNotes = "None";
            t.resolutionMsg = "Pending Admin review.";
            t.active = true;
            tickets.push_back(t);
            return t.id;
        }

        static void resolveTicket(int ticketId, string notes, string resolution) {
            for (auto& t : tickets) {
                if (t.id == ticketId && t.active) {
                    if (t.status == TicketStatus::RESOLVED) {
                        cout << "  [TICKET ALREADY RESOLVED]\n";
                        return;
                    }
                    t.status = TicketStatus::RESOLVED;
                    t.adminNotes = move(notes);
                    t.resolutionMsg = move(resolution);
                    cout << "  [TICKET #" << ticketId << " SUCCESSFULLY RESOLVED]\n";
                    return;
                }
            }
            cout << "  [ERROR: ACTIVE TICKET ID NOT FOUND]\n";
        }

        static void toggleSoftDelete(int ticketId) {
            for (auto& t : tickets) {
                if (t.id == ticketId) {
                    t.active = !t.active;
                    cout << "  [TICKET #" << ticketId << " " 
                         << (t.active ? "RESTORED TO ACTIVE" : "SOFT-DELETED / ARCHIVED") << "]\n";
                    return;
                }
            }
            cout << "  [ERROR: TICKET ID NOT FOUND]\n";
        }

        static void displayTickets(bool onlyOpen = false, const string& filterReporter = "", bool includeSoftDeleted = false) {
            bool found = false;
            cout << "\n=================== TICKET LIST ===================\n";
            for (const auto& t : tickets) {
                if (!includeSoftDeleted && !t.active) continue;
                if (onlyOpen && t.status == TicketStatus::RESOLVED) continue;
                if (!filterReporter.empty() && t.reporter != toUpper(filterReporter)) continue;

                found = true;
                cout << "---------------------------------------------------\n"
                     << left << setw(12) << "Ticket ID"   << ": #" << t.id << " [" << typeToString(t.type) << "]"
                     << (!t.active ? " [SOFT DELETED/ARCHIVED]" : "") << "\n"
                     << left << setw(12) << "Status"      << ": " << statusToString(t.status) << " | Urgency: " << t.urgency << "\n"
                     << left << setw(12) << "Reporter"    << ": " << t.reporter << " | Reference: " << t.targetRef << "\n"
                     << left << setw(12) << "Category"    << ": " << t.category << "\n"
                     << left << setw(12) << "Description" << ": " << t.description << "\n";
                if (t.status == TicketStatus::RESOLVED) {
                    cout << left << setw(12) << "Admin Note"  << ": " << t.adminNotes << "\n"
                         << left << setw(12) << "Resolution"  << ": " << t.resolutionMsg << "\n";
                }
            }
            if (!found) cout << "No matching tickets found.\n";
            cout << "===================================================\n";
        }

        static void loadTickets() {
            ifstream tFile("tickets.json");
            if (tFile.is_open() && tFile.peek() != std::ifstream::traits_type::eof()) {
                try {
                    json j; tFile >> j;
                    for (auto& item : j) {
                        Ticket t;
                        t.id = item["id"];
                        t.type = item["type"] == 0 ? TicketType::DRIVER_INCIDENT : TicketType::PASSENGER_COMPLAINT;
                        t.reporter = item["reporter"];
                        t.category = item["category"];
                        t.targetRef = item["targetRef"];
                        t.description = item["description"];
                        t.urgency = item["urgency"];
                        t.status = static_cast<TicketStatus>(item["status"]);
                        t.adminNotes = item["adminNotes"];
                        t.resolutionMsg = item["resolutionMsg"];
                        t.active = item.value("active", true);
                        tickets.push_back(t);
                        if (t.id >= nextId) nextId = t.id + 1;
                    }
                } catch (...) {}
            }
        }

        static void saveTickets() {
            json j = json::array();
            for (auto& t : tickets) {
                j.push_back({
                    {"id", t.id}, {"type", static_cast<int>(t.type)},
                    {"reporter", t.reporter}, {"category", t.category},
                    {"targetRef", t.targetRef}, {"description", t.description},
                    {"urgency", t.urgency}, {"status", static_cast<int>(t.status)},
                    {"adminNotes", t.adminNotes}, {"resolutionMsg", t.resolutionMsg},
                    {"active", t.active}
                });
            }
            ofstream tFile("tickets.json");
            if (tFile.is_open()) tFile << j.dump(4);
        }
    };

    vector<Ticket> TicketManager::tickets;
    int TicketManager::nextId = 1001;
}

/* ============================================================================
   SHARED CORE SYSTEM (Database & Entities)
   ============================================================================ */
struct Route {
    string id;
    string path; 
    bool active = true; 
};

class Driver {
    string id, name;
    bool active; 
public:
    Driver(string id, string name, bool active = true) 
        : id(toUpper(move(id))), name(toUpper(move(name))), active(active) {}
    
    string getId() const { return id; }
    string getName() const { return name; }
    bool isActive() const { return active; }
    void setActive(bool status) { active = status; }
};

class FareChart {
    vector<pair<string, double>> flatFares;
public:
    void setRate(const string& routeId, double flatRate) {
        string upperId = toUpper(routeId);
        for (auto& p : flatFares) {
            if (p.first == upperId) { p.second = flatRate; return; }
        }
        flatFares.push_back({upperId, flatRate});
    }

    double getRate(const string& routeId) const {
        string upperId = toUpper(routeId);
        for (const auto& p : flatFares) {
            if (p.first == upperId) return p.second;
        }
        return 0.0;
    }

    void loadFromFile(const string& path) {
        ifstream in(path);
        if (!in) return;
        string r; double rate;
        while (in >> r >> rate) setRate(r, rate);
    }

    void saveToFile(const string& path) const {
        ofstream out(path);
        for (const auto& p : flatFares) out << p.first << " " << p.second << "\n";
    }

    vector<string> getFormattedRates() const {
        vector<string> items;
        for (const auto& p : flatFares) {
            stringstream ss;
            ss << "[" << p.first << "] FLAT FARE: RS " << fixed << setprecision(2) << p.second;
            items.push_back(ss.str());
        }
        return items;
    }
};

class Vehicle {
protected:
    string regNo;
    int totalSeats;
    int availableSeats;
    string routeId;
    string driverId;
    bool active; 

    string dutyStatus; 
    double shiftCash;
    int pendingSignals;

public:
    Vehicle(string regNo, int totalSeats)
        : regNo(toUpper(move(regNo))), totalSeats(totalSeats), availableSeats(totalSeats),
          routeId("NONE"), driverId("UNASSIGNED"), active(true), dutyStatus("AT TERMINAL"), shiftCash(0.0), pendingSignals(0) {}
    
    virtual ~Vehicle() = default;

    string getRegNo() const { return regNo; }
    string getRouteId() const { return routeId; }
    string getDriverId() const { return driverId; }
    bool isActive() const { return active; }
    int getAvailableSeats() const { return availableSeats; }
    int getTotalSeats() const { return totalSeats; }
    string getDutyStatus() const { return dutyStatus; }
    double getShiftCash() const { return shiftCash; }
    int getPendingSignals() const { return pendingSignals; }
    
    void setRouteId(const string& r) { routeId = toUpper(r); }
    void setDriverId(const string& d) { driverId = toUpper(d); }
    void setStatus(bool status) { active = status; }
    
    void toggleDutyStatus() {
        if (dutyStatus == "AT TERMINAL") dutyStatus = "ON ROUTE";
        else dutyStatus = "AT TERMINAL";
    }
    
    void addSignal() { pendingSignals++; }
    void clearSignals() { pendingSignals = 0; }
    
    bool updatePassengers(int dropped, int boarded, double flatFare) {
        int currentlyOccupied = totalSeats - availableSeats;
        if (dropped > currentlyOccupied) return false; 
        if (boarded > (availableSeats + dropped)) return false; 

        availableSeats += dropped;
        availableSeats -= boarded;
        shiftCash += (boarded * flatFare);
        clearSignals(); 
        return true;
    }
    
    void loadV2Data(string dStatus, double cash, int signals, int availSeats) {
        dutyStatus = move(dStatus);
        shiftCash = cash;
        pendingSignals = signals;
        availableSeats = availSeats;
    }

    virtual string vehicleType() const = 0;

    virtual void displayInfo() const {
        cout << left << setw(15) << regNo << setw(12) << vehicleType()
             << setw(15) << (active ? dutyStatus : "DEACTIVATED") 
             << setw(10) << routeId 
             << setw(15) << driverId
             << availableSeats << "/" << totalSeats << " SEATS "
             << (!active ? "[SOFT DELETED]" : "") << "\n";
    }
};

class Bus : public Vehicle {
public:
    Bus(const string& regNo) : Vehicle(regNo, 40) {}
    string vehicleType() const override { return "BUS"; }
};

class Microbus : public Vehicle {
public:
    Microbus(const string& regNo) : Vehicle(regNo, 14) {}
    string vehicleType() const override { return "MICROBUS"; }
};

class TransportDatabase {
public:
    vector<Vehicle*> fleet;
    vector<Route> routes;
    vector<Driver> drivers;
    FareChart fareChart;

    TransportDatabase() { 
        fareChart.loadFromFile("flat_fares.txt");
        loadData();
        SupportSystem::TicketManager::loadTickets();
    }
    
    ~TransportDatabase() {
        saveData();
        SupportSystem::TicketManager::saveTickets();
        for (Vehicle* v : fleet) delete v;
    }

    void loadData() {
        ifstream rFile("routes.json");
        if (rFile.is_open() && rFile.peek() != std::ifstream::traits_type::eof()) {
            try {
                json j; rFile >> j;
                for (auto& item : j) {
                    routes.push_back({
                        toUpper(item["id"]), 
                        toUpper(item["path"]), 
                        item.value("active", true)
                    });
                }
            } catch (...) {}
        }

        ifstream dFile("drivers.json");
        if (dFile.is_open() && dFile.peek() != std::ifstream::traits_type::eof()) {
            try {
                json j; dFile >> j;
                for (auto& item : j) {
                    drivers.push_back(Driver(
                        item["id"], 
                        item["name"], 
                        item.value("active", true)
                    ));
                }
            } catch (...) {}
        }

        ifstream fFile("fleet.json");
        if (fFile.is_open() && fFile.peek() != std::ifstream::traits_type::eof()) {
            try {
                json j; fFile >> j;
                for (auto& item : j) {
                    Vehicle* v = nullptr;
                    if (toUpper(item["type"]) == "BUS") v = new Bus(item["regNo"]);
                    else if (toUpper(item["type"]) == "MICROBUS") v = new Microbus(item["regNo"]);
                    
                    if (v) {
                        v->setRouteId(item["routeId"]);
                        v->setDriverId(item["driverId"]);
                        v->setStatus(item.value("active", true));
                        
                        string ds = item.value("dutyStatus", "AT TERMINAL");
                        double sc = item.value("shiftCash", 0.0);
                        int ps = item.value("pendingSignals", 0);
                        int as = item.value("availableSeats", v->getTotalSeats());
                        
                        v->loadV2Data(ds, sc, ps, as);
                        fleet.push_back(v);
                    }
                }
            } catch (...) {}
        }
    }

    void saveData() {
        json jRoutes = json::array();
        for (auto& r : routes) jRoutes.push_back({{"id", r.id}, {"path", r.path}, {"active", r.active}});
        ofstream rFile("routes.json");
        if (rFile.is_open()) rFile << jRoutes.dump(4);

        json jDrivers = json::array();
        for (auto& d : drivers) jDrivers.push_back({{"id", d.getId()}, {"name", d.getName()}, {"active", d.isActive()}});
        ofstream dFile("drivers.json");
        if (dFile.is_open()) dFile << jDrivers.dump(4);

        json jFleet = json::array();
        for (Vehicle* v : fleet) {
            jFleet.push_back({
                {"regNo", v->getRegNo()}, {"type", v->vehicleType()},
                {"routeId", v->getRouteId()}, {"driverId", v->getDriverId()},
                {"active", v->isActive()}, {"dutyStatus", v->getDutyStatus()},
                {"shiftCash", v->getShiftCash()}, {"pendingSignals", v->getPendingSignals()},
                {"availableSeats", v->getAvailableSeats()}
            });
        }
        ofstream fFile("fleet.json");
        if (fFile.is_open()) fFile << jFleet.dump(4);
    }
};

/* ============================================================================
   MODULE 1: ADMIN 
   ============================================================================ */
namespace AdminModule {
    void interactiveFleetManagement(TransportDatabase& db) {
        int choice = -1;
        do {
            cout << "\n============= FLEET MANAGEMENT ================\n"
                 << "1. View Fleet Status (All Vehicles)\n"
                 << "2. Assign Driver & Route to Vehicle\n"
                 << "3. Toggle Vehicle Active Status (Soft Delete / Restore)\n"
                 << "0. Back\nChoice: ";
            choice = getValidInt();

            if (choice == 1) {
                cout << "\n--------------------- FLEET STATUS -------------------------------------------\n";
                cout << left << setw(15) << "REG NO" << setw(12) << "TYPE" << setw(15) << "STATUS" 
                     << setw(10) << "ROUTE" << setw(15) << "DRIVER" << "CAPACITY\n";
                cout << "------------------------------------------------------------------------------\n";
                for (Vehicle* v : db.fleet) v->displayInfo();
                cout << "------------------------------------------------------------------------------\n";
            } else if (choice == 2) {
                cout << "\n--- ACTIVE VEHICLES ---\n";
                for (Vehicle* v : db.fleet) {
                    if (v->isActive()) cout << v->getRegNo() << "   ";
                }
                cout << "\n\n--- ACTIVE DRIVERS ---\n";
                for (const auto& d : db.drivers) {
                    if (d.isActive()) cout << "[" << d.getId() << "] " << d.getName() << "   ";
                }
                cout << "\n\n--- ACTIVE ROUTES ---\n";
                for (const auto& r : db.routes) {
                    if (r.active) cout << "[" << r.id << "] " << r.path << "\n";
                }
                
                string reg; 
                cout << "\n\nSelect Vehicle Reg No: "; cin >> reg; reg = toUpper(reg);
                Vehicle* target = nullptr;
                for (Vehicle* v : db.fleet) { 
                    if (v->getRegNo() == reg) { target = v; break; } 
                }
                
                if (!target) { 
                    cout << "  [ERROR: VEHICLE NOT FOUND]\n"; 
                    continue; 
                }

                if (!target->isActive()) {
                    cout << "  [ERROR: CANNOT ASSIGN A SOFT-DELETED/INACTIVE VEHICLE. RESTORE IT FIRST.]\n";
                    continue;
                }
                
                string dId, rId;
                cout << "Assign Driver ID (or 'UNASSIGNED'): "; cin >> dId; dId = toUpper(dId);
                cout << "Assign Route ID (or 'NONE'): "; cin >> rId; rId = toUpper(rId);

                if (dId != "UNASSIGNED") {
                    bool validDriver = false;
                    for (const auto& d : db.drivers) {
                        if (d.getId() == dId && d.isActive()) { validDriver = true; break; }
                    }
                    if (!validDriver) {
                        cout << "  [ERROR: DRIVER ID IS INVALID OR SOFT-DELETED]\n";
                        continue;
                    }
                }

                if (rId != "NONE") {
                    bool validRoute = false;
                    for (const auto& r : db.routes) {
                        if (r.id == rId && r.active) { validRoute = true; break; }
                    }
                    if (!validRoute) {
                        cout << "  [ERROR: ROUTE ID IS INVALID OR SOFT-DELETED]\n";
                        continue;
                    }
                }
                
                target->setDriverId(dId);
                target->setRouteId(rId);
                cout << "  [VEHICLE ASSIGNMENTS UPDATED]\n";
            } else if (choice == 3) {
                string reg;
                cout << "Enter Vehicle Reg No to Toggle Active/Soft-Delete: "; cin >> reg; reg = toUpper(reg);
                bool found = false;
                for (Vehicle* v : db.fleet) {
                    if (v->getRegNo() == reg) {
                        v->setStatus(!v->isActive());
                        found = true;
                        cout << "  [VEHICLE " << reg << " IS NOW " << (v->isActive() ? "ACTIVE" : "SOFT-DELETED / INACTIVE") << "]\n";
                        break;
                    }
                }
                if (!found) cout << "  [ERROR: VEHICLE NOT FOUND]\n";
            }
        } while (choice != 0);
    }

    void interactiveManageRoutes(TransportDatabase& db) {
        int choice = -1;
        do {
            cout << "\n================ LOCAL ROUTES & FARES =============\n"
                 << "1. View Routes (Active & Inactive)\n"
                 << "2. Add New Route\n"
                 << "3. View Base Fare Chart\n"
                 << "4. Update Flat Fare for Route\n"
                 << "5. Toggle Route Active Status (Soft Delete / Restore)\n"
                 << "0. Back\nChoice: ";
            choice = getValidInt();

            switch (choice) {
                case 1: {
                    cout << "\n================= ALL ROUTES ======================\n";
                    for (auto& r : db.routes) {
                        cout << left << setw(8) << ("[" + r.id + "]") 
                             << setw(40) << r.path 
                             << (r.active ? " [ACTIVE]" : " [SOFT-DELETED / DECOMMISSIONED]") << "\n";
                    }
                    cout << "===================================================\n";
                    break;
                }
                case 2: {
                    string id, path;
                    cout << "New Route ID (e.g. R1): "; cin >> id; id = toUpper(id);
                    
                    bool exists = false;
                    for (auto& r : db.routes) if (r.id == id) { exists = true; break; }
                    if (exists) { cout << "  [ERROR: ROUTE ID EXISTS]\n"; break; }

                    cout << "Route Path (e.g. BIRGUNJ - GANDAK - SIMARA): "; 
                    cin >> ws; getline(cin, path);
                    db.routes.push_back({id, toUpper(path), true});
                    cout << "  [ROUTE ADDED]\n";
                    break;
                }
                case 3:
                    cout << "\n============== APPROVED BASE FARES =================\n";
                    printIn3Columns(db.fareChart.getFormattedRates());
                    cout << "===================================================\n";
                    break;
                case 4: {
                    cout << "\n================= ACTIVE ROUTES ===================\n";
                    for (auto& r : db.routes) {
                        if (r.active) cout << "[" << r.id << "] " << r.path << "\n";
                    }
                    cout << "===================================================\n";

                    string id; double rate;
                    cout << "Route ID: "; cin >> id; id = toUpper(id);
                    cout << "New Flat Fare (Rs): "; cin >> rate;
                    db.fareChart.setRate(id, rate);
                    db.fareChart.saveToFile("flat_fares.txt");
                    cout << "  [FLAT FARE UPDATED]\n";
                    break;
                }
                case 5: {
                    string id;
                    cout << "Enter Route ID to Toggle Active/Soft-Delete: "; cin >> id; id = toUpper(id);
                    bool found = false;
                    for (auto& r : db.routes) {
                        if (r.id == id) {
                            r.active = !r.active;
                            found = true;
                            cout << "  [ROUTE " << id << " IS NOW " << (r.active ? "ACTIVE" : "SOFT-DELETED / DECOMMISSIONED") << "]\n";
                            break;
                        }
                    }
                    if (!found) cout << "  [ERROR: ROUTE ID NOT FOUND]\n";
                    break;
                }
            }
        } while (choice != 0);
    }
    
    void interactiveManageDrivers(TransportDatabase& db) {
        int choice = -1;
        do {
            cout << "\n============= DRIVER MANAGEMENT ===============\n"
                 << "1. View All Drivers (Active & Inactive)\n"
                 << "2. Add New Driver\n"
                 << "3. Toggle Driver Active Status (Soft Delete / Restore)\n"
                 << "0. Back\nChoice: ";
            choice = getValidInt();

            if (choice == 1) {
                cout << "\n---------------- REGISTERED DRIVERS ------------\n";
                for (auto& d : db.drivers) {
                    cout << left << setw(10) << ("[" + d.getId() + "]") 
                         << setw(25) << d.getName() 
                         << (d.isActive() ? " [ACTIVE]" : " [SOFT-DELETED / DEACTIVATED]") << "\n";
                }
                cout << "------------------------------------------------\n";
            } else if (choice == 2) {
                string id, name;
                cout << "New Driver ID: "; cin >> id; id = toUpper(id);
                
                bool exists = false;
                for (auto& d : db.drivers) if (d.getId() == id) { exists = true; break; }
                if (exists) { cout << "  [ERROR: DRIVER ID EXISTS]\n"; continue; }

                cout << "Driver Name: "; cin >> ws; getline(cin, name);
                db.drivers.push_back(Driver(id, name, true));
                cout << "  [DRIVER ADDED]\n";
            } else if (choice == 3) {
                string id;
                cout << "Enter Driver ID to Toggle Active/Soft-Delete: "; cin >> id; id = toUpper(id);
                bool found = false;
                for (auto& d : db.drivers) {
                    if (d.getId() == id) {
                        d.setActive(!d.isActive());
                        found = true;
                        cout << "  [DRIVER " << id << " IS NOW " << (d.isActive() ? "ACTIVE" : "SOFT-DELETED / DEACTIVATED") << "]\n";
                        
                        if (!d.isActive()) {
                            for (Vehicle* v : db.fleet) {
                                if (v->getDriverId() == id) {
                                    v->setDriverId("UNASSIGNED");
                                    cout << "  [NOTICE: VEHICLE " << v->getRegNo() << " UNASSIGNED FROM THIS DRIVER]\n";
                                }
                            }
                        }
                        break;
                    }
                }
                if (!found) cout << "  [ERROR: DRIVER ID NOT FOUND]\n";
            }
        } while(choice != 0);
    }

    void interactiveHelpdesk() {
        int choice;
        do {
            cout << "\n============= INCIDENT HELPDESK ===============\n"
                 << "1. View Active Tickets\n"
                 << "2. View Open Tickets Only\n"
                 << "3. Resolve a Ticket\n"
                 << "4. Toggle Soft-Delete / Archive a Ticket\n"
                 << "5. View All Tickets (Including Soft-Deleted)\n"
                 << "0. Back\nChoice: ";
            choice = getValidInt();

            if (choice == 1) SupportSystem::TicketManager::displayTickets(false, "", false);
            else if (choice == 2) SupportSystem::TicketManager::displayTickets(true, "", false);
            else if (choice == 3) {
                int tId;
                cout << "Enter Ticket ID to Resolve: "; tId = getValidInt();
                string notes, resolution;
                cout << "Internal Admin Notes: "; cin >> ws; getline(cin, notes);
                cout << "Message to Reporter: "; getline(cin, resolution);
                SupportSystem::TicketManager::resolveTicket(tId, notes, resolution);
            } else if (choice == 4) {
                int tId;
                cout << "Enter Ticket ID to Soft-Delete/Restore: "; tId = getValidInt();
                SupportSystem::TicketManager::toggleSoftDelete(tId);
            } else if (choice == 5) {
                SupportSystem::TicketManager::displayTickets(false, "", true);
            }
        } while (choice != 0);
    }

    void generateDailyReport(TransportDatabase& db) {
        double totalRevenue = 0;
        int activeVehicles = 0;
        
        cout << "\n================ ADMIN DAILY REPORT ===============\n";
        cout << left << setw(15) << "VEHICLE" << setw(15) << "STATUS" << "CASH COLLECTED\n";
        cout << "---------------------------------------------------\n";
        for(Vehicle* v : db.fleet) {
            if(v->isActive()) {
                activeVehicles++;
                totalRevenue += v->getShiftCash();
                cout << left << setw(15) << v->getRegNo() << setw(15) << v->getDutyStatus() 
                     << "RS " << fixed << setprecision(2) << v->getShiftCash() << "\n";
            }
        }
        cout << "---------------------------------------------------\n";
        cout << left << setw(30) << "TOTAL FLEET REVENUE:" << "RS " << fixed << setprecision(2) << totalRevenue << "\n";
        cout << "===================================================\n";
    }

    void runAdminModule(TransportDatabase& db) {
        int choice;
        do {
            cout << "\n================ ADMIN DASHBOARD ==================\n"
                 << "1. Fleet Management (Route & Driver Assignment)\n"
                 << "2. Local Routes & Base Fares\n"
                 << "3. Driver Management\n"
                 << "4. Incident & Complaint Helpdesk\n"
                 << "5. Generate Fleet Revenue Report\n"
                 << "0. Back to System Menu\nSelect Option: ";
            choice = getValidInt();
            
            switch (choice) {
                case 1: interactiveFleetManagement(db); break;
                case 2: interactiveManageRoutes(db); break;
                case 3: interactiveManageDrivers(db); break;
                case 4: interactiveHelpdesk(); break;
                case 5: generateDailyReport(db); break;
                case 0: cout << "  [SAVING SYSTEM STATE... EXITING ADMIN DASHBOARD]\n"; break;
                default: cout << "  [ERROR: INVALID SELECTION]\n"; break;
            }
        } while (choice != 0);
    }
}

/* ============================================================================
   MODULE 2: DRIVER 
   ============================================================================ */
namespace DriverModule {
    void runDriverModule(TransportDatabase& db) {
        string driverId;
        cout << "\nEnter your Driver ID: "; cin >> ws; getline(cin, driverId);
        driverId = toUpper(driverId);

        Driver* currentDriver = nullptr;
        for (auto& d : db.drivers) {
            if (d.getId() == driverId) {
                if (!d.isActive()) {
                    cout << "  [ACCESS DENIED: THIS DRIVER ACCOUNT IS SOFT-DELETED / DEACTIVATED]\n";
                    return;
                }
                currentDriver = &d; 
                break; 
            }
        }

        if (!currentDriver) {
            cout << "  [ERROR: DRIVER ID NOT FOUND]\n"; return;
        }
        
        Vehicle* assignedVehicle = nullptr;
        for (Vehicle* v : db.fleet) {
            if (v->getDriverId() == currentDriver->getId() && v->isActive()) { 
                assignedVehicle = v; 
                break; 
            }
        }

        if (!assignedVehicle) {
            cout << "  [ERROR: NO ACTIVE VEHICLE ASSIGNED TO YOU TODAY]\n"; return;
        }

        int choice;
        do {
            double flatFare = db.fareChart.getRate(assignedVehicle->getRouteId());
            cout << "\n================ DRIVER DASHBOARD =================\n"
                 << left << setw(15) << "LOGGED IN AS"   << ": " << currentDriver->getName() << "\n"
                 << left << setw(15) << "VEHICLE"        << ": " << assignedVehicle->getRegNo() << " [" << assignedVehicle->vehicleType() << "]\n"
                 << left << setw(15) << "DUTY STATUS"    << ": " << assignedVehicle->getDutyStatus() << "\n"
                 << left << setw(15) << "SEATS AVAIL"    << ": " << assignedVehicle->getAvailableSeats() << " / " << assignedVehicle->getTotalSeats() << "\n"
                 << left << setw(15) << "PENDING SIGNALS"<< ": " << assignedVehicle->getPendingSignals() << " Passengers Waiting\n"
                 << left << setw(15) << "SHIFT CASH"     << ": RS " << fixed << setprecision(2) << assignedVehicle->getShiftCash() << "\n"
                 << "---------------------------------------------------\n"
                 << "1. Update Passenger Count (Bus Stop Arrival)\n"
                 << "2. Toggle Duty Status (On Route / At Terminal)\n"
                 << "3. Report Field Incident to Admin\n"
                 << "4. View My Helpdesk Tickets\n"
                 << "0. Logout\nSelect Option: ";
            choice = getValidInt();

            switch (choice) {
                case 1: {
                    if (assignedVehicle->getDutyStatus() != "ON ROUTE") {
                        cout << "  [ERROR: CANNOT UPDATE SEATS WHILE AT TERMINAL]\n";
                        break;
                    }
                    int dropped, boarded;
                    cout << "Passengers Dropped Off : "; dropped = getValidInt();
                    cout << "Passengers Boarded     : "; boarded = getValidInt();
                    
                    if (assignedVehicle->updatePassengers(dropped, boarded, flatFare)) {
                        cout << "  [SEATS UPDATED] Cash Collected: RS " << fixed << setprecision(2) << (boarded * flatFare) << "\n";
                    } else {
                        cout << "  [ERROR: INVALID PASSENGER MATH. CHECK CAPACITY.]\n";
                    }
                    break;
                }
                case 2:
                    assignedVehicle->toggleDutyStatus();
                    cout << "  [STATUS CHANGED TO: " << assignedVehicle->getDutyStatus() << "]\n";
                    break;
                case 3: {
                    string cat, desc, urg;
                    cout << "Incident Category (e.g. BREAKDOWN, ACCIDENT): "; cin >> ws; getline(cin, cat);
                    cout << "Description: "; getline(cin, desc);
                    cout << "Urgency (LOW/MED/HIGH): "; cin >> urg;
                    int tId = SupportSystem::TicketManager::createTicket(
                        SupportSystem::TicketType::DRIVER_INCIDENT, 
                        currentDriver->getName(), cat, assignedVehicle->getRegNo(), desc, urg
                    );
                    cout << "  [INCIDENT FILED. TICKET ID: #" << tId << "]\n";
                    break;
                }
                case 4:
                    SupportSystem::TicketManager::displayTickets(false, currentDriver->getName(), false);
                    break;
            }
        } while (choice != 0);
    }
}

/* ============================================================================
   MODULE 3: PASSENGER 
   ============================================================================ */
namespace PassengerModule {
    void runPassengerModule(TransportDatabase& db) {
        int choice;
        do {
            cout << "\n================ PASSENGER DASHBOARD ==============\n"
                 << "1. View Active Routes & Live Board\n"
                 << "2. Signal a Bus (I am waiting at a stop)\n"
                 << "3. Submit Complaint / Feedback\n"
                 << "4. View Status of My Complaints\n"
                 << "0. Back to Main Menu\nSelect Option: ";
            choice = getValidInt();

            switch (choice) {
                case 1: {
                    cout << "\n================= ACTIVE ROUTES ===================\n";
                    for (auto& r : db.routes) {
                        if (r.active) {
                            cout << left << setw(6) << ("[" + r.id + "]") << r.path << "\n";
                        }
                    }
                    cout << "---------------------------------------------------\n";
                    string targetRoute;
                    cout << "Enter Route ID to view live vehicles: "; cin >> targetRoute;
                    targetRoute = toUpper(targetRoute);

                    bool activeRoute = false;
                    for (auto& r : db.routes) {
                        if (r.id == targetRoute && r.active) { activeRoute = true; break; }
                    }

                    if (!activeRoute) {
                        cout << "  [NOTICE: THIS ROUTE IS INACTIVE OR DOES NOT EXIST]\n";
                        break;
                    }

                    cout << "\n================ LIVE BUS STATUS ==================\n";
                    cout << left << setw(15) << "REG NO" << setw(12) << "TYPE" 
                         << setw(15) << "STATUS" << setw(15) << "SEATS EMPTY" << "FLAT FARE\n";
                    cout << "---------------------------------------------------\n";
                    
                    bool found = false;
                    double fare = db.fareChart.getRate(targetRoute);
                    for (Vehicle* v : db.fleet) {
                        if (v->isActive() && v->getRouteId() == targetRoute) {
                            found = true;
                            cout << left << setw(15) << v->getRegNo() << setw(12) << v->vehicleType()
                                 << setw(15) << v->getDutyStatus() 
                                 << v->getAvailableSeats() << "/" << setw(12) << v->getTotalSeats() 
                                 << "RS " << fixed << setprecision(2) << fare << "\n";
                        }
                    }
                    if (!found) cout << "  [NO ACTIVE VEHICLES ON THIS ROUTE CURRENTLY]\n";
                    cout << "===================================================\n";
                    break;
                }
                case 2: {
                    cout << "\n================= SIGNAL A BUS ====================\n";
                    for (auto& r : db.routes) {
                        if (r.active) cout << left << setw(6) << ("[" + r.id + "]") << r.path << "\n";
                    }
                    cout << "---------------------------------------------------\n";
                    string targetRoute;
                    cout << "Which Route are you waiting for?: "; cin >> targetRoute;
                    targetRoute = toUpper(targetRoute);
                    
                    bool signaled = false;
                    for (Vehicle* v : db.fleet) {
                        if (v->isActive() && v->getDutyStatus() == "ON ROUTE" && v->getRouteId() == targetRoute) {
                            v->addSignal();
                            signaled = true;
                        }
                    }
                    
                    if(signaled) cout << "  [SUCCESS: DRIVERS ON ROUTE " << targetRoute << " HAVE BEEN ALERTED]\n";
                    else cout << "  [NOTICE: NO BUSES CURRENTLY 'ON ROUTE' FOR " << targetRoute << "]\n";
                    break;
                }
                case 3: {
                    string name, cat, ref, desc;
                    cout << "Your Name: "; cin >> ws; getline(cin, name);
                    cout << "Complaint Category (e.g. OVERCHARGING, RUDE STAFF): "; getline(cin, cat);
                    cout << "Vehicle Reg No / Route ID: "; cin >> ref;
                    cout << "Details: "; cin >> ws; getline(cin, desc);
                    int tId = SupportSystem::TicketManager::createTicket(
                        SupportSystem::TicketType::PASSENGER_COMPLAINT, 
                        name, cat, ref, desc, "MEDIUM"
                    );
                    cout << "  [COMPLAINT FILED. TICKET ID: #" << tId << "]\n";
                    break;
                }
                case 4: {
                    string name;
                    cout << "Enter the exact name you used to report the complaint: "; cin >> ws; getline(cin, name);
                    SupportSystem::TicketManager::displayTickets(false, name, false);
                    break;
                }
            }
        } while (choice != 0);
    }
}

/* ============================================================================
   MAIN SYSTEM ENTRY
   ============================================================================ */
int main() {
    TransportDatabase globalDB;
    int role;
    
    do {
        cout << "\n======== TRANSPORT MANAGEMENT SYSTEM V 2.4 ========\n"
             << "1. Passenger Dashboard\n"
             << "2. Driver Dashboard\n"
             << "3. Admin Dashboard\n"
             << "0. Exit System\n"
             << "Select Role: ";
             
        role = getValidInt();

        switch (role) {
            case 1: PassengerModule::runPassengerModule(globalDB); break;
            case 2: DriverModule::runDriverModule(globalDB); break;
            case 3: AdminModule::runAdminModule(globalDB); break;
            case 0: cout << "  [SAVING SYSTEM STATE... SHUTTING DOWN]\n"; break;
            default: cout << "  [ERROR: INVALID SELECTION]\n";
        }
    } while (role != 0);

    return 0;
}