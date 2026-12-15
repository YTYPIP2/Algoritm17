#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

class Student {
public:
    string name, faculty;
    int year;
    double grade;

    Student(const string& n, int y, const string& f, double g)
        : name(n), faculty(f), year(y), grade(g) {
        if (name.empty() || faculty.empty() || year < 1 || year > 8 || !(grade >= 0 && grade <= 5))
            throw invalid_argument("Invalid student");
    }
    virtual ~Student() = default;
    virtual string type() const = 0;

    void write(ostream& out) const {
        out << type() << ' ' << quoted(name) << ' ' << year << ' ' << quoted(faculty)
            << ' ' << grade << '\n';
    }
};

class Bachelor : public Student {
public:
    using Student::Student;
    string type() const override { return "bachelor"; }
};

class Master : public Student {
public:
    using Student::Student;
    string type() const override { return "master"; }
};

class PhD : public Student {
public:
    using Student::Student;
    string type() const override { return "phd"; }
};

using Students = vector<unique_ptr<Student>>;

void endLine(istream& input) {
    input >> ws;
    if (!input.eof())
        throw invalid_argument("Extra input");
}

unique_ptr<Student> readStudent(istream& input) {
    string type, name, faculty;
    int year;
    double grade;
    if (!(input >> type >> quoted(name) >> year >> quoted(faculty) >> grade))
        throw invalid_argument("Student fields");
    endLine(input);
    if (type == "bachelor")
        return make_unique<Bachelor>(name, year, faculty, grade);
    if (type == "master")
        return make_unique<Master>(name, year, faculty, grade);
    if (type == "phd")
        return make_unique<PhD>(name, year, faculty, grade);
    throw invalid_argument("Student type");
}

void save(const Students& students) {
    ofstream file("students.txt");
    if (!file)
        throw runtime_error("Cannot open file");
    file << setprecision(17);
    for (const auto& student : students)
        student->write(file);
    file.close();
    if (!file)
        throw runtime_error("Cannot save file");
}

// загружаем во временный список
void load(Students& students) {
    ifstream file("students.txt");
    if (!file)
        throw runtime_error("Cannot open file");
    Students loaded;
    string line;
    while (getline(file, line)) {
        istringstream row(line);
        loaded.push_back(readStudent(row));
    }
    if (!file.eof())
        throw runtime_error("Cannot read file");
    students.swap(loaded);
}

void sortBy(Students& students, istream& input) {
    string key;
    input >> key;
    endLine(input);
    if (key != "name" && key != "year" && key != "grade")
        throw invalid_argument("Sort key");
    stable_sort(students.begin(), students.end(), [&](const auto& a, const auto& b) {
        if (key == "name")
            return a->name < b->name;
        if (key == "year")
            return a->year < b->year;
        return a->grade > b->grade;
    });
    cout << "Sorted: " << key << '\n';
}

void findBy(const Students& students, istream& input) {
    string key, value;
    input >> key;
    int year = 0;
    if (key == "year") {
        if (!(input >> year) || year < 1 || year > 8)
            throw invalid_argument("Year");
    } else if (key == "name" || key == "faculty") {
        if (!(input >> quoted(value)))
            throw invalid_argument("Search value");
    } else {
        throw invalid_argument("Search key");
    }
    endLine(input);
    cout << "Found:";
    bool found = false;
    for (const auto& s : students)
        if ((key == "year" && s->year == year) || (key == "name" && s->name == value)
            || (key == "faculty" && s->faculty == value)) {
            cout << ' ' << quoted(s->name);
            found = true;
        }
    if (!found)
        cout << " none";
    cout << '\n';
}

int main() {
    Students students;
    cout << "1 Add 2 List 3 Sort 4 Find 5 Remove 6 Save 7 Load 0 Exit\n";
    cout << fixed << setprecision(1);
    string line;
    while (getline(cin, line)) {
        try {
            istringstream input(line);
            int command;
            if (!(input >> command))
                throw invalid_argument("Invalid command");
            if (command == 0) {
                endLine(input);
                cout << "Bye\n";
                break;
            }
            if (command == 1) {
                students.push_back(readStudent(input));
                cout << "Added\n";
            } else if (command == 2) {
                endLine(input);
                for (size_t i = 0; i < students.size(); ++i) {
                    cout << i << ' ';
                    students[i]->write(cout);
                }
            } else if (command == 3) {
                sortBy(students, input);
            } else if (command == 4) {
                findBy(students, input);
            } else if (command == 5) {
                int index;
                if (!(input >> index) || index < 0 || static_cast<size_t>(index) >= students.size())
                    throw out_of_range("Index");
                endLine(input);
                cout << "Removed: " << students[index]->name << '\n';
                students.erase(students.begin() + index);
            } else if (command == 6) {
                endLine(input);
                save(students);
                cout << "Saved: " << students.size() << '\n';
            } else if (command == 7) {
                endLine(input);
                load(students);
                cout << "Loaded: " << students.size() << '\n';
            } else {
                throw invalid_argument("Invalid command");
            }
        } catch (const exception& error) {
            cout << "Error: " << error.what() << '\n';
        }
    }
}
