#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <limits>
#include <ctime>
#include <stdexcept>
using namespace std;

//  CUSTOM EXCEPTION CLASSES
class SystemException : public exception {
protected:
    string message;
public:
    SystemException(const string& msg) : message(msg) {}
    virtual const char* what() const noexcept override {
        return message.c_str();
    }
};

class FileException : public SystemException {
public:
    FileException(const string& msg) : SystemException("FILE ERROR: " + msg) {}
};

class ValidationException : public SystemException {
public:
    ValidationException(const string& msg) : SystemException("VALIDATION ERROR: " + msg) {}
};

class DataException : public SystemException {
public:
    DataException(const string& msg) : SystemException("DATA ERROR: " + msg) {}
};

class LoginException : public SystemException {
public:
    LoginException(const string& msg) : SystemException("LOGIN ERROR: " + msg) {}
};

//  UTILITY FUNCTIONS
void cls() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void line(char c = '-', int n = 58) {
    cout << "  " << string(n, c) << "\n";
}

void header(string title) {
    cls();
    line('=');
    int pad = (58 - (int)title.size()) / 2;
    if (pad < 0) pad = 0;
    cout << "  " << string(pad, ' ') << title << "\n";
    line('=');
    cout << "\n";
}

void ok(string msg) { cout << "\n  [OK]  " << msg << "\n"; }
void err(string msg) { cout << "\n  [!!]  " << msg << "\n"; }

void pause() {
    cout << "\n  Press Enter to continue...";
    cin.get();
}

string today() {
    try {
        time_t t = time(0);
        if (t == -1) throw SystemException("Failed to get current time");
        tm* lt = localtime(&t);
        if (lt == nullptr) throw SystemException("Failed to convert time");
        char b[20];
        strftime(b, sizeof(b), "%d/%m/%Y", lt);
        return string(b);
    } catch (const exception& e) {
        err(e.what());
        return "01/01/2024";
    }
}

string input(string prompt) {
    string s;
    cout << "  " << prompt;
    getline(cin, s);
    return s;
}

int inputInt(string prompt, int lo, int hi) {
    int v;
    while (true) {
        try {
            cout << "  " << prompt;
            if (cin >> v) {
                if (v < lo || v > hi) {
                    throw ValidationException("Number must be between " + to_string(lo) + " and " + to_string(hi));
                }
                cin.ignore(1000, '\n');
                return v;
            } else {
                throw ValidationException("Invalid input - please enter a number");
            }
        } catch (const ValidationException& e) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "  " << e.what() << "\n";
        }
    }
}

double inputDouble(string prompt) {
    double v;
    while (true) {
        try {
            cout << "  " << prompt;
            if (cin >> v) {
                cin.ignore(1000, '\n');
                return v;
            } else {
                throw ValidationException("Invalid input - please enter a valid number");
            }
        } catch (const ValidationException& e) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "  " << e.what() << "\n";
        }
    }
}

//  BASE CLASS: Person   (Encapsulation + Polymorphism)
class Person {
protected:
    string id, name, email, phone;

public:
    // Constructor
    Person() {}
    Person(string id, string name, string email, string phone)
        : id(id), name(name), email(email), phone(phone) {}

    // Virtual Destructor
    virtual ~Person() {}

    // Getters — Encapsulation
    string getID() { return id; }
    string getName() { return name; }
    string getEmail() { return email; }
    string getPhone() { return phone; }

    // Virtual functions — Polymorphism
    virtual string getRole() { return "Person"; }
    virtual void showInfo() {
        cout << "  ID    : " << id << "\n"
             << "  Name  : " << name << "\n"
             << "  Email : " << email << "\n"
             << "  Phone : " << phone << "\n";
    }
};

//  CLASS: Student   (Inheritance from Person)
class Student : public Person {
private:
    string dept, semester;
    double cgpa;

public:
    // Constructor & Destructor
    Student() : cgpa(0.0) {}
    Student(string id, string name, string email, string phone,
            string dept, string sem, double cgpa = 0.0)
        : Person(id, name, email, phone), dept(dept), semester(sem), cgpa(cgpa) {
        if (cgpa < 0.0 || cgpa > 4.0) {
            throw ValidationException("CGPA must be between 0.0 and 4.0");
        }
    }
    ~Student() {}

    // Getters & Setters — Encapsulation
    string getDept() { return dept; }
    string getSem() { return semester; }
    double getCGPA() { return cgpa; }
    void setCGPA(double c) {
        if (c < 0.0 || c > 4.0) {
            throw ValidationException("CGPA must be between 0.0 and 4.0");
        }
        cgpa = c;
    }

    // Override — Polymorphism
    string getRole() override { return "Student"; }
    void showInfo() override {
        line();
        cout << "  STUDENT PROFILE  [" << getRole() << "]\n";
        line();
        Person::showInfo();
        cout << "  Dept  : " << dept << "\n"
             << "  Sem   : " << semester << "\n"
             << fixed << setprecision(2)
             << "  CGPA  : " << cgpa << "\n";
        line();
    }

    // File system — save and load
    string toCSV() {
        return id + "|" + name + "|" + email + "|" + phone + "|" + dept + "|" + semester + "|" + to_string(cgpa);
    }

    void fromCSV(string row) {
        try {
            stringstream ss(row);
            string t[7];
            for (int i = 0; i < 7; i++) {
                if (!getline(ss, t[i], '|')) {
                    throw DataException("Invalid CSV format for student record");
                }
            }
            id = t[0];
            name = t[1];
            email = t[2];
            phone = t[3];
            dept = t[4];
            semester = t[5];
            cgpa = stod(t[6]);
            if (cgpa < 0.0 || cgpa > 4.0) {
                throw ValidationException("CGPA out of valid range");
            }
        } catch (const invalid_argument& e) {
            throw DataException("Failed to parse student data: " + string(e.what()));
        }
    }
};

//  CLASS: GradeRecord
class GradeRecord {
private:
    string studentID, course, grade;
    double marks;

public:
    // Constructor & Destructor
    GradeRecord() : marks(0.0) {}
    GradeRecord(string sid, string c, string g, double m)
        : studentID(sid), course(c), grade(g), marks(m) {
        if (m < 0.0 || m > 100.0) {
            throw ValidationException("Marks must be between 0 and 100");
        }
    }
    ~GradeRecord() {}

    // Getters — Encapsulation
    string getStudentID() { return studentID; }
    string getCourse() { return course; }
    string getGrade() { return grade; }
    double getMarks() { return marks; }

    // Setters for update
    void setMarks(double m) {
        if (m < 0.0 || m > 100.0) {
            throw ValidationException("Marks must be between 0 and 100");
        }
        marks = m;
    }
    void setGrade(string g) { grade = g; }

    // File system
    string toCSV() {
        return studentID + "|" + course + "|" + to_string(marks) + "|" + grade;
    }

    void fromCSV(string row) {
        try {
            stringstream ss(row);
            string t[4];
            for (int i = 0; i < 4; i++) {
                if (!getline(ss, t[i], '|')) {
                    throw DataException("Invalid CSV format for grade record");
                }
            }
            studentID = t[0];
            course = t[1];
            marks = stod(t[2]);
            grade = t[3];
            if (marks < 0.0 || marks > 100.0) {
                throw ValidationException("Marks out of valid range");
            }
        } catch (const invalid_argument& e) {
            throw DataException("Failed to parse grade data: " + string(e.what()));
        }
    }
};

//  CLASS: AttendRecord
class AttendRecord {
private:
    string studentID, studentName, date;
    bool present;

public:
    // Constructor & Destructor
    AttendRecord() : present(false) {}
    AttendRecord(string sid, string sname, string d, bool p)
        : studentID(sid), studentName(sname), date(d), present(p) {}
    ~AttendRecord() {}

    // Getters — Encapsulation
    string getStudentID() { return studentID; }
    string getStudentName() { return studentName; }
    string getDate() { return date; }
    bool isPresent() { return present; }

    // File system
    string toCSV() {
        return studentID + "|" + studentName + "|" + date + "|" + (present ? "1" : "0");
    }

    void fromCSV(string row) {
        try {
            stringstream ss(row);
            string t[4];
            for (int i = 0; i < 4; i++) {
                if (!getline(ss, t[i], '|')) {
                    throw DataException("Invalid CSV format for attendance record");
                }
            }
            studentID = t[0];
            studentName = t[1];
            date = t[2];
            present = (t[3] == "1");
        } catch (const exception& e) {
            throw DataException("Failed to parse attendance data: " + string(e.what()));
        }
    }
};

//  CLASS: FeeRecord
class FeeRecord {
private:
    string feeID, studentID, studentName, type, date;
    double amount;
    bool paid;

public:
    // Constructor & Destructor
    FeeRecord() : amount(0.0), paid(false) {}
    FeeRecord(string fid, string sid, string sname, string t, string d, double amt)
        : feeID(fid), studentID(sid), studentName(sname), type(t), date(d), amount(amt), paid(false) {
        if (amt <= 0.0) {
            throw ValidationException("Fee amount must be greater than 0");
        }
    }
    ~FeeRecord() {}

    // Getters — Encapsulation
    string getFeeID() { return feeID; }
    string getStudentID() { return studentID; }
    string getStudentName() { return studentName; }
    string getType() { return type; }
    double getAmount() { return amount; }
    bool isPaid() { return paid; }
    string getPaidStatus() { return paid ? "PAID" : "UNPAID"; }

    void markPaid() { paid = true; }

    // File system
    string toCSV() {
        return feeID + "|" + studentID + "|" + studentName + "|" + type + "|" + date + "|" + to_string(amount) + "|" + (paid ? "1" : "0");
    }

    void fromCSV(string row) {
        try {
            stringstream ss(row);
            string t[7];
            for (int i = 0; i < 7; i++) {
                if (!getline(ss, t[i], '|')) {
                    throw DataException("Invalid CSV format for fee record");
                }
            }
            feeID = t[0];
            studentID = t[1];
            studentName = t[2];
            type = t[3];
            date = t[4];
            amount = stod(t[5]);
            paid = (t[6] == "1");
            if (amount <= 0.0) {
                throw ValidationException("Fee amount must be greater than 0");
            }
        } catch (const invalid_argument& e) {
            throw DataException("Failed to parse fee data: " + string(e.what()));
        }
    }
};

// ============================================================
//  CLASS: Notice
// ============================================================

class Notice {
private:
    string nID, title, body, date, postedBy;

public:
    // Constructor & Destructor
    Notice() {}
    Notice(string id, string t, string b, string d, string by)
        : nID(id), title(t), body(b), date(d), postedBy(by) {
        if (id.empty() || t.empty() || d.empty() || by.empty()) {
            throw ValidationException("Notice fields cannot be empty");
        }
    }
    ~Notice() {}

    // Getters — Encapsulation
    string getNID() { return nID; }
    string getTitle() { return title; }
    string getBody() { return body; }
    string getDate() { return date; }
    string getPostedBy() { return postedBy; }

    void showNotice() {
        line('-');
        cout << "  ID: " << nID << "   Date: " << date << "   By: " << postedBy << "\n"
             << "  Title : " << title << "\n"
             << "  " << body << "\n";
    }

    // File system
    string toCSV() { return nID + "|" + title + "|" + body + "|" + date + "|" + postedBy; }

    void fromCSV(string row) {
        try {
            stringstream ss(row);
            if (!getline(ss, nID, '|') || !getline(ss, title, '|') ||
                !getline(ss, body, '|') || !getline(ss, date, '|') ||
                !getline(ss, postedBy, '|')) {
                throw DataException("Invalid CSV format for notice");
            }
        } catch (const exception& e) {
            throw DataException("Failed to parse notice data: " + string(e.what()));
        }
    }
};

// ============================================================
//  CLASS: UserAccount
// ============================================================

class UserAccount {
private:
    string username, password, role, linkedID;

public:
    // Constructor & Destructor
    UserAccount() {}
    UserAccount(string u, string p, string r, string lid)
        : username(u), password(p), role(r), linkedID(lid) {
        if (u.empty() || p.empty() || r.empty()) {
            throw ValidationException("Username, password, and role cannot be empty");
        }
    }
    ~UserAccount() {}

    // Getters — Encapsulation
    string getUsername() { return username; }
    string getPassword() { return password; }
    string getRole() { return role; }
    string getLinkedID() { return linkedID; }

    void setPassword(string p) {
        if (p.empty()) {
            throw ValidationException("Password cannot be empty");
        }
        password = p;
    }

    bool checkLogin(string u, string p) {
        return (username == u && password == p);
    }

    // File system
    string toCSV() { return username + "|" + password + "|" + role + "|" + linkedID; }

    void fromCSV(string row) {
        try {
            stringstream ss(row);
            if (!getline(ss, username, '|') || !getline(ss, password, '|') ||
                !getline(ss, role, '|') || !getline(ss, linkedID, '|')) {
                throw DataException("Invalid CSV format for user account");
            }
        } catch (const exception& e) {
            throw DataException("Failed to parse user data: " + string(e.what()));
        }
    }
};

// ============================================================
//  MAIN SYSTEM CLASS  — Encapsulation: all data is private
// ============================================================

class UniversitySystem {
private:
    vector<Student> students;
    vector<GradeRecord> grades;
    vector<AttendRecord> attendance;
    vector<FeeRecord> fees;
    vector<Notice> notices;
    vector<UserAccount> users;

    string loggedUser, loggedRole, loggedID;
    int feeCounter = 6001;
    int noticeCounter = 7001;

    // ==================== SAVE (File System) ====================

    void saveStudents() {
        try {
            ofstream f("students.txt");
            if (!f.is_open()) throw FileException("Cannot open students.txt for writing");
            for (int i = 0; i < (int)students.size(); i++)
                f << students[i].toCSV() << "\n";
            f.close();
        } catch (const FileException& e) {
            err(e.what());
        }
    }

    void saveGrades() {
        try {
            ofstream f("grades.txt");
            if (!f.is_open()) throw FileException("Cannot open grades.txt for writing");
            for (int i = 0; i < (int)grades.size(); i++)
                f << grades[i].toCSV() << "\n";
            f.close();
        } catch (const FileException& e) {
            err(e.what());
        }
    }

    void saveAttend() {
        try {
            ofstream f("attendance.txt");
            if (!f.is_open()) throw FileException("Cannot open attendance.txt for writing");
            for (int i = 0; i < (int)attendance.size(); i++)
                f << attendance[i].toCSV() << "\n";
            f.close();
        } catch (const FileException& e) {
            err(e.what());
        }
    }

    void saveFees() {
        try {
            ofstream f("fees.txt");
            if (!f.is_open()) throw FileException("Cannot open fees.txt for writing");
            for (int i = 0; i < (int)fees.size(); i++)
                f << fees[i].toCSV() << "\n";
            f.close();
        } catch (const FileException& e) {
            err(e.what());
        }
    }

    void saveNotices() {
        try {
            ofstream f("notices.txt");
            if (!f.is_open()) throw FileException("Cannot open notices.txt for writing");
            for (int i = 0; i < (int)notices.size(); i++)
                f << notices[i].toCSV() << "\n";
            f.close();
        } catch (const FileException& e) {
            err(e.what());
        }
    }

    void saveUsers() {
        try {
            ofstream f("users.txt");
            if (!f.is_open()) throw FileException("Cannot open users.txt for writing");
            for (int i = 0; i < (int)users.size(); i++)
                f << users[i].toCSV() << "\n";
            f.close();
        } catch (const FileException& e) {
            err(e.what());
        }
    }

    // ==================== LOAD (File System) ====================

    void loadStudents() {
        try {
            ifstream f("students.txt");
            if (!f.is_open()) return;
            string row;
            while (getline(f, row)) {
                if (row.empty()) continue;
                try {
                    Student s;
                    s.fromCSV(row);
                    students.push_back(s);
                } catch (const DataException& e) {
                    err("Skipping invalid student record: " + string(e.what()));
                }
            }
            f.close();
        } catch (const exception& e) {
            err("Error loading students: " + string(e.what()));
        }
    }

    void loadGrades() {
        try {
            ifstream f("grades.txt");
            if (!f.is_open()) return;
            string row;
            while (getline(f, row)) {
                if (row.empty()) continue;
                try {
                    GradeRecord g;
                    g.fromCSV(row);
                    grades.push_back(g);
                } catch (const DataException& e) {
                    err("Skipping invalid grade record: " + string(e.what()));
                }
            }
            f.close();
        } catch (const exception& e) {
            err("Error loading grades: " + string(e.what()));
        }
    }

    void loadAttend() {
        try {
            ifstream f("attendance.txt");
            if (!f.is_open()) return;
            string row;
            while (getline(f, row)) {
                if (row.empty()) continue;
                try {
                    AttendRecord r;
                    r.fromCSV(row);
                    attendance.push_back(r);
                } catch (const DataException& e) {
                    err("Skipping invalid attendance record: " + string(e.what()));
                }
            }
            f.close();
        } catch (const exception& e) {
            err("Error loading attendance: " + string(e.what()));
        }
    }

    void loadFees() {
        try {
            ifstream f("fees.txt");
            if (!f.is_open()) return;
            string row;
            int mx = 6000;
            while (getline(f, row)) {
                if (row.empty()) continue;
                try {
                    FeeRecord r;
                    r.fromCSV(row);
                    fees.push_back(r);
                    int n = stoi(r.getFeeID().substr(2));
                    if (n > mx) mx = n;
                } catch (const DataException& e) {
                    err("Skipping invalid fee record: " + string(e.what()));
                }
            }
            f.close();
            feeCounter = mx + 1;
        } catch (const exception& e) {
            err("Error loading fees: " + string(e.what()));
        }
    }

    void loadNotices() {
        try {
            ifstream f("notices.txt");
            if (!f.is_open()) {
                users.push_back(UserAccount("admin", "admin123", "Admin", ""));
                users.push_back(UserAccount("registrar", "reg123", "Registrar", ""));
                users.push_back(UserAccount("teacher", "teach123", "Teacher", ""));
                saveUsers();
                return;
            }
            string row;
            int mx = 7000;
            while (getline(f, row)) {
                if (row.empty()) continue;
                try {
                    Notice n;
                    n.fromCSV(row);
                    notices.push_back(n);
                    int id = stoi(n.getNID().substr(2));
                    if (id > mx) mx = id;
                } catch (const DataException& e) {
                    err("Skipping invalid notice: " + string(e.what()));
                }
            }
            f.close();
            noticeCounter = mx + 1;
        } catch (const exception& e) {
            err("Error loading notices: " + string(e.what()));
        }
    }

    void loadUsers() {
        try {
            ifstream f("users.txt");
            if (!f.is_open()) {
                users.push_back(UserAccount("admin", "admin123", "Admin", ""));
                users.push_back(UserAccount("registrar", "reg123", "Registrar", ""));
                users.push_back(UserAccount("teacher", "teach123", "Teacher", ""));
                saveUsers();
                return;
            }
            string row;
            while (getline(f, row)) {
                if (row.empty()) continue;
                try {
                    UserAccount u;
                    u.fromCSV(row);
                    users.push_back(u);
                } catch (const DataException& e) {
                    err("Skipping invalid user: " + string(e.what()));
                }
            }
            f.close();

            if (users.empty()) {
                users.push_back(UserAccount("admin", "admin123", "Admin", ""));
                users.push_back(UserAccount("registrar", "reg123", "Registrar", ""));
                users.push_back(UserAccount("teacher", "teach123", "Teacher", ""));
                saveUsers();
            }
        } catch (const exception& e) {
            err("Error loading users: " + string(e.what()));
        }
    }

    void seedStudents() {
        try {
            if (!students.empty()) return;
            students.push_back(Student("STU001", "Ratul Ahmed", "ratul@iubat.edu", "01711-001", "CSE", "3rd", 3.75));
            students.push_back(Student("STU002", "Nadia Islam", "nadia@iubat.edu", "01711-002", "CSE", "3rd", 3.50));
            students.push_back(Student("STU003", "Tanvir Hasan", "tanvir@iubat.edu", "01711-003", "EEE", "5th", 3.20));
            students.push_back(Student("STU004", "Mitu Begum", "mitu@iubat.edu", "01711-004", "BBA", "1st", 3.90));
            students.push_back(Student("STU005", "Sumon Roy", "sumon@iubat.edu", "01711-005", "CSE", "1st", 2.80));
            saveStudents();
            for (int i = 0; i < (int)students.size(); i++) {
                string sid = students[i].getID();
                users.push_back(UserAccount(sid, sid, "Student", sid));
            }
            saveUsers();
        } catch (const exception& e) {
            err("Error seeding students: " + string(e.what()));
        }
    }

    // ==================== HELPERS ====================

    int findStudent(string id) {
        for (int i = 0; i < (int)students.size(); i++)
            if (students[i].getID() == id) return i;
        return -1;
    }

    int findUser(string username) {
        for (int i = 0; i < (int)users.size(); i++)
            if (users[i].getUsername() == username) return i;
        return -1;
    }

    string letterGrade(double m) {
        if (m >= 80) return "A+";
        if (m >= 75) return "A";
        if (m >= 70) return "A-";
        if (m >= 65) return "B+";
        if (m >= 60) return "B";
        if (m >= 55) return "B-";
        if (m >= 50) return "C+";
        if (m >= 45) return "C";
        if (m >= 40) return "D";
        return "F";
    }

    double gradePoint(string g) {
        if (g == "A+") return 4.00;
        if (g == "A") return 3.75;
        if (g == "A-") return 3.50;
        if (g == "B+") return 3.25;
        if (g == "B") return 3.00;
        if (g == "B-") return 2.75;
        if (g == "C+") return 2.50;
        if (g == "C") return 2.25;
        if (g == "D") return 2.00;
        return 0.0;
    }

    // ==================== SHARED VIEWS ====================

    void viewAllStudents() {
        if (students.empty()) {
            cout << "  No students.\n";
            return;
        }
        cout << "  " << left << setw(10) << "ID" << setw(20) << "Name"
             << setw(8) << "Dept" << setw(6) << "Sem"
             << "CGPA\n";
        line();
        for (int i = 0; i < (int)students.size(); i++)
            cout << "  " << left
                 << setw(10) << students[i].getID()
                 << setw(20) << students[i].getName()
                 << setw(8) << students[i].getDept()
                 << setw(6) << students[i].getSem()
                 << fixed << setprecision(2) << students[i].getCGPA() << "\n";
    }

    void viewGradesOf(string sid) {
        bool found = false;
        double pts = 0.0;
        int cnt = 0;
        cout << "  " << left << setw(22) << "Course" << setw(10) << "Marks" << "Grade\n";
        line('-');
        for (int i = 0; i < (int)grades.size(); i++) {
            if (grades[i].getStudentID() == sid) {
                found = true;
                cout << "  " << left << setw(22) << grades[i].getCourse()
                     << setw(10) << grades[i].getMarks()
                     << grades[i].getGrade() << "\n";
                pts += gradePoint(grades[i].getGrade());
                cnt++;
            }
        }
        if (!found) {
            cout << "  No grades found.\n";
            return;
        }
        line('-');
        cout << "  GPA: " << fixed << setprecision(2) << (cnt > 0 ? pts / cnt : 0.0) << "\n";
    }

    void viewAttendOf(string sid) {
        int tot = 0, pr = 0;
        cout << "\n  " << left << setw(14) << "Date" << "Status\n";
        line('-', 28);
        for (int i = 0; i < (int)attendance.size(); i++) {
            if (attendance[i].getStudentID() == sid) {
                tot++;
                if (attendance[i].isPresent()) pr++;
                cout << "  " << left << setw(14) << attendance[i].getDate()
                     << (attendance[i].isPresent() ? "Present" : "Absent") << "\n";
            }
        }
        if (!tot) {
            cout << "  No attendance records found.\n";
            return;
        }
        double pct = 100.0 * pr / tot;
        line('-', 28);
        cout << "  Present: " << pr << "/" << tot
             << "  (" << fixed << setprecision(1) << pct << "%)\n";
        if (pct < 75.0) cout << "  WARNING: Below 75%! Risk of exam denial.\n";
    }

    void viewAllNotices() {
        if (notices.empty()) {
            cout << "  No notices.\n";
            return;
        }
        for (int i = 0; i < (int)notices.size(); i++)
            notices[i].showNotice();
        line('-');
    }

    void changeMyPassword() {
        header("CHANGE PASSWORD");
        string old = input("Current Password: ");
        string nw = input("New Password    : ");
        string cf = input("Confirm New     : ");
        if (nw != cf) {
            err("Passwords do not match.");
            pause();
            return;
        }
        try {
            int ui = findUser(loggedUser);
            if (ui != -1 && users[ui].getPassword() == old) {
                users[ui].setPassword(nw);
                saveUsers();
                ok("Password changed successfully!");
            } else {
                err("Current password is wrong.");
            }
        } catch (const ValidationException& e) {
            err(e.what());
        }
        pause();
    }

    // ==================== LOGIN ====================

    bool login() {
        int tries = 0;
        while (tries < 3) {
            try {
                header("IUBAT UNIVERSITY MANAGEMENT SYSTEM");
                cout << "  Default Accounts:\n"
                     << "  Admin      ->  admin      / admin123\n"
                     << "  Registrar  ->  registrar  / reg123\n"
                     << "  Teacher    ->  teacher    / teach123\n"
                     << "  Student    ->  STU001     / STU001\n\n";
                if (tries > 0)
                    cout << "  Attempts left: " << (3 - tries) << "\n\n";

                string u = input("Username : ");
                string p = input("Password : ");

                for (int i = 0; i < (int)users.size(); i++) {
                    if (users[i].checkLogin(u, p)) {
                        loggedUser = u;
                        loggedRole = users[i].getRole();
                        loggedID = users[i].getLinkedID();
                        cls();
                        line('=');
                        cout << "  Login successful!  Welcome, " << u
                             << "  [" << loggedRole << "]\n";
                        line('=');
                        cout << "\n";
                        pause();
                        return true;
                    }
                }
                err("Wrong username or password.");
                tries++;
                pause();
            } catch (const exception& e) {
                err("Login error: " + string(e.what()));
                tries++;
                pause();
            }
        }
        cout << "\n  Too many failed attempts. Exiting.\n";
        return false;
    }

    // ==================== STUDENT MANAGEMENT ====================

    void manageStudents() {
        while (true) {
            header("STUDENT MANAGEMENT");
            cout << "  [1] Add Student\n  [2] View All\n  [3] Search by ID\n"
                 << "  [4] Update CGPA\n  [5] Remove Student\n  [0] Back\n\n";
            int ch = inputInt("Choice: ", 0, 5);
            if (ch == 0) break;

            if (ch == 1) {
                header("ADD STUDENT");
                try {
                    string id = input("Student ID  : ");
                    if (findStudent(id) != -1) {
                        err("ID already exists.");
                        pause();
                        continue;
                    }
                    string name = input("Full Name   : ");
                    string email = input("Email       : ");
                    string phone = input("Phone       : ");
                    string dept = input("Department  : ");
                    string sem = input("Semester    : ");
                    students.push_back(Student(id, name, email, phone, dept, sem));
                    saveStudents();
                    if (findUser(id) == -1) {
                        users.push_back(UserAccount(id, id, "Student", id));
                        saveUsers();
                    }
                    ok("Student added!  Login: username=" + id + "  password=" + id);
                } catch (const ValidationException& e) {
                    err(e.what());
                } catch (const exception& e) {
                    err("Error adding student: " + string(e.what()));
                }
                pause();

            } else if (ch == 2) {
                header("ALL STUDENTS");
                viewAllStudents();
                pause();

            } else if (ch == 3) {
                header("SEARCH STUDENT");
                try {
                    string id = input("Student ID: ");
                    int idx = findStudent(id);
                    if (idx == -1) {
                        err("Not found.");
                    } else {
                        Person* p = &students[idx];
                        p->showInfo();
                    }
                } catch (const exception& e) {
                    err("Search error: " + string(e.what()));
                }
                pause();

            } else if (ch == 4) {
                header("UPDATE CGPA");
                try {
                    string id = input("Student ID: ");
                    int idx = findStudent(id);
                    if (idx == -1) {
                        err("Not found.");
                        pause();
                        continue;
                    }
                    cout << "  Current CGPA: " << fixed << setprecision(2)
                         << students[idx].getCGPA() << "\n";
                    double c = inputDouble("New CGPA (0.0 to 4.0): ");
                    students[idx].setCGPA(c);
                    saveStudents();
                    ok("CGPA updated.");
                } catch (const ValidationException& e) {
                    err(e.what());
                } catch (const exception& e) {
                    err("Error updating CGPA: " + string(e.what()));
                }
                pause();

            } else if (ch == 5) {
                header("REMOVE STUDENT");
                try {
                    string id = input("Student ID: ");
                    int idx = findStudent(id);
                    if (idx == -1) {
                        err("Not found.");
                        pause();
                        continue;
                    }
                    cout << "  Name: " << students[idx].getName() << "\n";
                    int cf = inputInt("Confirm delete? [1=Yes  0=No]: ", 0, 1);
                    if (cf == 1) {
                        students.erase(students.begin() + idx);
                        saveStudents();
                        int ui = findUser(id);
                        if (ui != -1) {
                            users.erase(users.begin() + ui);
                            saveUsers();
                        }
                        ok("Student removed.");
                    } else {
                        cout << "  Cancelled.\n";
                    }
                } catch (const exception& e) {
                    err("Error removing student: " + string(e.what()));
                }
                pause();
            }
        }
    }

    // ==================== ATTENDANCE ====================

    void manageAttendance() {
        while (true) {
            header("ATTENDANCE");
            cout << "  [1] Take Attendance (Full Class)\n  [2] Mark Single Student\n"
                 << "  [3] View by Student\n  [4] View by Date\n  [0] Back\n\n";
            int ch = inputInt("Choice: ", 0, 4);
            if (ch == 0) break;

            if (ch == 1) {
                header("TAKE ATTENDANCE - FULL CLASS");
                try {
                    if (students.empty()) {
                        cout << "  No students.\n";
                        pause();
                        continue;
                    }
                    cout << "  Today: " << today() << "\n";
                    int td = inputInt("Use today's date? [1=Yes  0=Manual]: ", 0, 1);
                    string date = (td == 1) ? today() : input("Date (DD/MM/YYYY): ");
                    cout << "\n  For each student: 1=Present  0=Absent  S=Skip\n";
                    line();
                    int pr = 0, sk = 0;
                    for (int i = 0; i < (int)students.size(); i++) {
                        cout << "  " << left << setw(10) << students[i].getID()
                             << setw(20) << students[i].getName() << ": ";
                        string inp;
                        getline(cin, inp);
                        if (inp == "S" || inp == "s") {
                            sk++;
                            continue;
                        }
                        bool present = (inp == "1");
                        attendance.push_back(AttendRecord(students[i].getID(), students[i].getName(), date, present));
                        if (present) pr++;
                    }
                    saveAttend();
                    line();
                    cout << "  Done! Present: " << pr << "/" << ((int)students.size() - sk)
                         << "  Skipped: " << sk << "\n";
                } catch (const exception& e) {
                    err("Error taking attendance: " + string(e.what()));
                }
                pause();

            } else if (ch == 2) {
                header("MARK SINGLE STUDENT");
                try {
                    string id = input("Student ID: ");
                    int idx = findStudent(id);
                    if (idx == -1) {
                        err("Student not found.");
                        pause();
                        continue;
                    }
                    cout << "  Student: " << students[idx].getName() << "\n";
                    int td = inputInt("Use today? [1=Yes  0=Manual]: ", 0, 1);
                    string date = (td == 1) ? today() : input("Date (DD/MM/YYYY): ");
                    int p = inputInt("Present? [1=Yes  0=No]: ", 0, 1);
                    attendance.push_back(AttendRecord(students[idx].getID(), students[idx].getName(), date, (p == 1)));
                    saveAttend();
                    ok("Attendance marked.");
                } catch (const exception& e) {
                    err("Error marking attendance: " + string(e.what()));
                }
                pause();

            } else if (ch == 3) {
                header("ATTENDANCE REPORT - BY STUDENT");
                string id = input("Student ID: ");
                int idx = findStudent(id);
                if (idx != -1) cout << "  Name: " << students[idx].getName() << "\n";
                viewAttendOf(id);
                pause();

            } else if (ch == 4) {
                header("ATTENDANCE REPORT - BY DATE");
                try {
                    int td = inputInt("Use today? [1=Yes  0=Manual]: ", 0, 1);
                    string date = (td == 1) ? today() : input("Date (DD/MM/YYYY): ");
                    int tot = 0, pr = 0;
                    cout << "\n  " << left << setw(12) << "ID" << setw(20) << "Name" << "Status\n";
                    line();
                    for (int i = 0; i < (int)attendance.size(); i++) {
                        if (attendance[i].getDate() == date) {
                            tot++;
                            if (attendance[i].isPresent()) pr++;
                            cout << "  " << left << setw(12) << attendance[i].getStudentID()
                                 << setw(20) << attendance[i].getStudentName()
                                 << (attendance[i].isPresent() ? "Present" : "Absent") << "\n";
                        }
                    }
                    if (!tot) {
                        cout << "  No records for " << date << "\n";
                    } else {
                        line();
                        cout << "  Present: " << pr << "/" << tot << "\n";
                    }
                } catch (const exception& e) {
                    err("Error viewing attendance: " + string(e.what()));
                }
                pause();
            }
        }
    }

    // ==================== GRADING ====================

    void manageGrades() {
        while (true) {
            header("GRADING");
            cout << "  [1] Add / Update Grade\n  [2] View Student Grades\n  [0] Back\n\n";
            int ch = inputInt("Choice: ", 0, 2);
            if (ch == 0) break;

            if (ch == 1) {
                header("ADD / UPDATE GRADE");
                try {
                    string sid = input("Student ID : ");
                    if (findStudent(sid) == -1) {
                        err("Student not found.");
                        pause();
                        continue;
                    }
                    string course = input("Course     : ");
                    double marks = inputDouble("Marks (0-100): ");
                    string lg = letterGrade(marks);
                    bool updated = false;
                    for (int i = 0; i < (int)grades.size(); i++) {
                        if (grades[i].getStudentID() == sid && grades[i].getCourse() == course) {
                            grades[i].setMarks(marks);
                            grades[i].setGrade(lg);
                            updated = true;
                            break;
                        }
                    }
                    if (!updated) grades.push_back(GradeRecord(sid, course, lg, marks));
                    saveGrades();
                    ok(string(updated ? "Updated" : "Added") + ": " + course + " | " + lg);
                } catch (const ValidationException& e) {
                    err(e.what());
                } catch (const exception& e) {
                    err("Error managing grade: " + string(e.what()));
                }
                pause();

            } else if (ch == 2) {
                header("GRADE REPORT");
                string sid = input("Student ID: ");
                int idx = findStudent(sid);
                if (idx != -1) cout << "  Name: " << students[idx].getName() << "\n\n";
                viewGradesOf(sid);
                pause();
            }
        }
    }

    // ==================== FEE MANAGEMENT ====================

    void manageFees() {
        while (true) {
            header("FEE MANAGEMENT");
            cout << "  [1] Add Fee Record\n  [2] Mark as Paid\n"
                 << "  [3] View All Fees\n  [4] Student Fee Summary\n  [0] Back\n\n";
            int ch = inputInt("Choice: ", 0, 4);
            if (ch == 0) break;

            if (ch == 1) {
                header("ADD FEE RECORD");
                try {
                    string sid = input("Student ID  : ");
                    int idx = findStudent(sid);
                    string sname = (idx != -1) ? students[idx].getName() : input("Student Name: ");
                    string type = input("Fee Type    : ");
                    double amt = inputDouble("Amount (BDT): ");
                    fees.push_back(FeeRecord("FE" + to_string(feeCounter++), sid, sname, type, today(), amt));
                    saveFees();
                    ok("Fee added! ID: FE" + to_string(feeCounter - 1));
                } catch (const ValidationException& e) {
                    err(e.what());
                } catch (const exception& e) {
                    err("Error adding fee: " + string(e.what()));
                }
                pause();

            } else if (ch == 2) {
                header("MARK FEE AS PAID");
                try {
                    string fid = input("Fee ID: ");
                    bool found = false;
                    for (int i = 0; i < (int)fees.size(); i++) {
                        if (fees[i].getFeeID() == fid) {
                            fees[i].markPaid();
                            saveFees();
                            ok("Marked as PAID.");
                            found = true;
                            break;
                        }
                    }
                    if (!found) err("Fee ID not found.");
                } catch (const exception& e) {
                    err("Error marking fee: " + string(e.what()));
                }
                pause();

            } else if (ch == 3) {
                header("ALL FEE RECORDS");
                try {
                    if (fees.empty()) {
                        cout << "  No records.\n";
                    } else {
                        cout << "  " << left << setw(8) << "FeeID" << setw(12) << "StuID"
                             << setw(18) << "Name" << setw(14) << "Type"
                             << setw(10) << "Amount" << "Status\n";
                        line();
                        for (int i = 0; i < (int)fees.size(); i++)
                            cout << "  " << left
                                 << setw(8) << fees[i].getFeeID()
                                 << setw(12) << fees[i].getStudentID()
                                 << setw(18) << fees[i].getStudentName()
                                 << setw(14) << fees[i].getType()
                                 << setw(10) << fixed << setprecision(2) << fees[i].getAmount()
                                 << fees[i].getPaidStatus() << "\n";
                    }
                } catch (const exception& e) {
                    err("Error viewing fees: " + string(e.what()));
                }
                pause();

            } else if (ch == 4) {
                header("STUDENT FEE SUMMARY");
                try {
                    string sid = input("Student ID: ");
                    int idx = findStudent(sid);
                    if (idx != -1) cout << "  Name: " << students[idx].getName() << "\n\n";
                    double tot = 0, unpd = 0;
                    bool found = false;
                    cout << "  " << left << setw(8) << "ID" << setw(16) << "Type"
                         << setw(10) << "Amount" << "Status\n";
                    line('-');
                    for (int i = 0; i < (int)fees.size(); i++) {
                        if (fees[i].getStudentID() == sid) {
                            found = true;
                            cout << "  " << left
                                 << setw(8) << fees[i].getFeeID()
                                 << setw(16) << fees[i].getType()
                                 << setw(10) << fixed << setprecision(2) << fees[i].getAmount()
                                 << fees[i].getPaidStatus() << "\n";
                            tot += fees[i].getAmount();
                            if (!fees[i].isPaid()) unpd += fees[i].getAmount();
                        }
                    }
                    if (!found) {
                        cout << "  No fee records for this student.\n";
                    } else {
                        line('-');
                        cout << "  Total: " << tot << "  Unpaid: " << unpd << " BDT\n";
                    }
                } catch (const exception& e) {
                    err("Error viewing student fees: " + string(e.what()));
                }
                pause();
            }
        }
    }

    // ==================== NOTICE BOARD ====================

    void manageNotices() {
        while (true) {
            header("NOTICE BOARD");
            cout << "  [1] Post Notice\n  [2] View All Notices\n"
                 << "  [3] Delete Notice\n  [0] Back\n\n";
            int ch = inputInt("Choice: ", 0, 3);
            if (ch == 0) break;

            if (ch == 1) {
                header("POST NOTICE");
                try {
                    string title = input("Title  : ");
                    string body = input("Notice : ");
                    string nid = "NT" + to_string(noticeCounter++);
                    notices.push_back(Notice(nid, title, body, today(), loggedUser));
                    saveNotices();
                    ok("Notice posted! ID: " + nid);
                } catch (const ValidationException& e) {
                    err(e.what());
                } catch (const exception& e) {
                    err("Error posting notice: " + string(e.what()));
                }
                pause();

            } else if (ch == 2) {
                header("ALL NOTICES");
                viewAllNotices();
                pause();

            } else if (ch == 3) {
                header("DELETE NOTICE");
                try {
                    string nid = input("Notice ID: ");
                    bool found = false;
                    for (int i = 0; i < (int)notices.size(); i++) {
                        if (notices[i].getNID() == nid) {
                            notices.erase(notices.begin() + i);
                            saveNotices();
                            ok("Notice deleted.");
                            found = true;
                            break;
                        }
                    }
                    if (!found) err("Notice not found.");
                } catch (const exception& e) {
                    err("Error deleting notice: " + string(e.what()));
                }
                pause();
            }
        }
    }

    // ==================== USER MANAGEMENT (Admin only) ====================

    void manageUsers() {
        while (true) {
            header("USER MANAGEMENT");
            cout << "  [1] View All Users\n  [2] Add Staff Account\n"
                 << "  [3] Reset User Password\n  [0] Back\n\n";
            int ch = inputInt("Choice: ", 0, 3);
            if (ch == 0) break;

            if (ch == 1) {
                header("ALL USERS");
                cout << "  " << left << setw(16) << "Username" << setw(14) << "Role" << "LinkedID\n";
                line();
                for (int i = 0; i < (int)users.size(); i++)
                    cout << "  " << left
                         << setw(16) << users[i].getUsername()
                         << setw(14) << users[i].getRole()
                         << users[i].getLinkedID() << "\n";
                pause();

            } else if (ch == 2) {
                header("ADD STAFF ACCOUNT");
                try {
                    string uname = input("Username : ");
                    if (findUser(uname) != -1) {
                        err("Username already exists.");
                        pause();
                        continue;
                    }
                    string pass = input("Password : ");
                    cout << "  Role: [1]Admin  [2]Registrar  [3]Teacher\n";
                    int r = inputInt("Role: ", 1, 3);
                    string role = (r == 1 ? "Admin" : r == 2 ? "Registrar" : "Teacher");
                    users.push_back(UserAccount(uname, pass, role, ""));
                    saveUsers();
                    ok("Account created: " + uname + " [" + role + "]");
                } catch (const ValidationException& e) {
                    err(e.what());
                } catch (const exception& e) {
                    err("Error creating account: " + string(e.what()));
                }
                pause();

            } else if (ch == 3) {
                header("RESET PASSWORD");
                try {
                    string uname = input("Username: ");
                    int ui = findUser(uname);
                    if (ui == -1) {
                        err("User not found.");
                        pause();
                        continue;
                    }
                    string newPass = input("New Password: ");
                    users[ui].setPassword(newPass);
                    saveUsers();
                    ok("Password reset for: " + uname);
                } catch (const ValidationException& e) {
                    err(e.what());
                } catch (const exception& e) {
                    err("Error resetting password: " + string(e.what()));
                }
                pause();
            }
        }
    }

    // ==================== STUDENT PORTAL ====================

    void studentPortal() {
        try {
            int idx = findStudent(loggedID);
            if (idx == -1) {
                err("Student record not found.");
                pause();
                return;
            }

            Person* p = &students[idx];

            while (true) {
                header("STUDENT PORTAL");
                cout << "  Welcome, " << p->getName() << "  [" << p->getRole() << "]\n\n"
                     << "  [1] My Profile\n  [2] My Attendance\n  [3] My Grades\n"
                     << "  [4] My Fees\n  [5] View Notices\n  [6] Change Password\n  [0] Logout\n\n";
                int ch = inputInt("Choice: ", 0, 6);
                if (ch == 0) return ;

                if (ch == 1) {
                    header("MY PROFILE");
                    p->showInfo();
                    pause();
                } else if (ch == 2) {
                    header("MY ATTENDANCE");
                    viewAttendOf(loggedID);
                    pause();
                } else if (ch == 3) {
                    header("MY GRADES");
                    viewGradesOf(loggedID);
                    pause();
                } else if (ch == 4) {
                    header("MY FEES");
                    double tot = 0, unpd = 0;
                    bool found = false;
                    cout << "  " << left << setw(8) << "ID" << setw(16) << "Type"
                         << setw(10) << "Amount" << "Status\n";
                    line('-');
                    for (int i = 0; i < (int)fees.size(); i++) {
                        if (fees[i].getStudentID() == loggedID) {
                            found = true;
                            cout << "  " << left
                                 << setw(8) << fees[i].getFeeID()
                                 << setw(16) << fees[i].getType()
                                 << setw(10) << fixed << setprecision(2) << fees[i].getAmount()
                                 << fees[i].getPaidStatus() << "\n";
                            tot += fees[i].getAmount();
                            if (!fees[i].isPaid()) unpd += fees[i].getAmount();
                        }
                    }
                    if (!found) {
                        cout << "  No fee records yet.\n";
                    } else {
                        line('-');
                        cout << "  Total: " << tot << "  Unpaid: " << unpd << " BDT\n";
                    }
                    pause();
                } else if (ch == 5) {
                    header("NOTICE BOARD");
                    viewAllNotices();
                    pause();
                } else if (ch == 6) {
                    changeMyPassword();
                }
            }
        } catch (const exception& e) {
            err("Student portal error: " + string(e.what()));
            pause();
        }
    }

    // ==================== ROLE MENUS ====================

    double adminMenu() {
        while (true) {
            header("ADMIN PANEL");
            cout << "  Logged in as: " << loggedUser << "  [Admin]\n\n"
                 << "  [1] Student Management\n  [2] Attendance\n  [3] Grading\n"
                 << "  [4] Fee Management\n  [5] Notice Board\n  [6] User Management\n"
                 << "  [7] Dashboard\n  [8] Change Password\n  [0] Logout\n\n";
            string ch;
            cout << "  Select: ";
            getline(cin, ch);
            if (ch == "0") {
                cls();
                cout << "\n  Goodbye!\n\n";
                return login()  ;
            } else if (ch == "1")
                manageStudents();
            else if (ch == "2")
                manageAttendance();
            else if (ch == "3")
                manageGrades();
            else if (ch == "4")
                manageFees();
            else if (ch == "5")
                manageNotices();
            else if (ch == "6")
                manageUsers();
            else if (ch == "7") {
                header("DASHBOARD");
                line();
                cout << "  Students    : " << students.size() << "\n"
                     << "  Grade Rec.  : " << grades.size() << "\n"
                     << "  Attend Rec. : " << attendance.size() << "\n"
                     << "  Fee Records : " << fees.size() << "\n"
                     << "  Notices     : " << notices.size() << "\n"
                     << "  Users       : " << users.size() << "\n";
                line();
                pause();
            } else if (ch == "8")
                changeMyPassword();
            else
                cout << "  Invalid option.\n";
        }
    }

    double registrarMenu() {
        while (true) {
            header("REGISTRAR PANEL");
            cout << "  Logged in as: " << loggedUser << "  [Registrar]\n\n"
                 << "  [1] Student Management\n  [2] Fee Management\n"
                 << "  [3] Notice Board\n  [4] View All Students\n"
                 << "  [5] Change Password\n  [0] Logout\n\n";
            string ch;
            cout << "  Select: ";
            getline(cin, ch);
            if (ch == "0") {
                cls();
                cout << "\n  Goodbye!\n\n";
                return login() ;
            } else if (ch == "1")
                manageStudents();
            else if (ch == "2")
                manageFees();
            else if (ch == "3")
                manageNotices();
            else if (ch == "4") {
                header("ALL STUDENTS");
                viewAllStudents();
                pause();
            } else if (ch == "5")
                changeMyPassword();
            else
                cout << "  Invalid option.\n";
        }
    }

    double  teacherMenu() {
        while (true) {
            header("TEACHER PANEL");
            cout << "  Logged in as: " << loggedUser << "  [Teacher]\n\n"
                 << "  [1] Attendance\n  [2] Grading\n  [3] View All Students\n"
                 << "  [4] Notice Board\n  [5] Change Password\n  [0] Logout\n\n";
            string ch;
            cout << "  Select: ";
            getline(cin, ch);
            if (ch == "0") {
                cls();
                cout << "\n  Goodbye!\n\n";
                return login() ;
            } else if (ch == "1")
                manageAttendance();
            else if (ch == "2")
                manageGrades();
            else if (ch == "3") {
                header("ALL STUDENTS");
                viewAllStudents();
                pause();
            } else if (ch == "4")
                manageNotices();
            else if (ch == "5")
                changeMyPassword();
            else
                cout << "  Invalid option.\n";
        }
    }

public:
    // Constructor — loads all data when program starts
    UniversitySystem() {
        try {
            loadUsers();
            loadStudents();
            seedStudents();
            loadGrades();
            loadAttend();
            loadFees();
            loadNotices();
        } catch (const exception& e) {
            err("Initialization error: " + string(e.what()));
        }
    }

    // Destructor — called when program exits
    ~UniversitySystem() {
        try {
            cout << "\n  System closed. All data saved.\n\n";
        } catch (const exception& e) {
            cout << "\n  Error during shutdown: " << e.what() << "\n\n";
        }
    }

    void run() {
        try {
            if (!login()) return;
            if (loggedRole == "Admin")
                adminMenu();
            else if (loggedRole == "Registrar")
                registrarMenu();
            else if (loggedRole == "Teacher")
                teacherMenu();
            else
                studentPortal();
        } catch (const exception& e) {
            err("System error: " + string(e.what()));
        }
    }
};
// ============================================================
//  MAIN
// ============================================================
int main() {
    try {
        UniversitySystem sys;
        sys.run();
    } catch (const exception& e) {
        cerr << "\n  CRITICAL ERROR: " << e.what() << "\n\n";
        return 1;
    }
    return 0;
}
