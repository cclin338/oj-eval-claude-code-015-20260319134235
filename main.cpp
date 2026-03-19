#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstring>

struct Record {
    char key[64];
    int value;
    bool active;

    Record() {
        memset(key, 0, 64);
        value = 0;
        active = true;
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    // Database file
    std::fstream db("database.db", std::ios::in | std::ios::out | std::ios::binary);
    if (!db.is_open()) {
        std::ofstream create("database.db");
        create.close();
        db.open("database.db", std::ios::in | std::ios::out | std::ios::binary);
    }

    int n;
    std::cin >> n;
    std::cin.ignore(1000000, '\n');

    std::string line;
    for (int i = 0; i < n; ++i) {
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "insert") {
            std::string key;
            int value;
            iss >> key >> value;

            // Check if already exists
            bool exists = false;
            db.seekg(0, std::ios::beg);
            db.clear();
            Record rec;
            while (db.read(reinterpret_cast<char*>(&rec), sizeof(Record))) {
                if (rec.active && std::string(rec.key) == key && rec.value == value) {
                    exists = true;
                    break;
                }
            }
            db.clear();

            if (!exists) {
                // Add new record
                db.seekp(0, std::ios::end);
                Record newRec;
                newRec.active = true;
                strncpy(newRec.key, key.c_str(), 63);
                newRec.key[63] = '\0';
                newRec.value = value;
                db.write(reinterpret_cast<const char*>(&newRec), sizeof(Record));
                db.flush();
            }
        } else if (cmd == "delete") {
            std::string key;
            int value;
            iss >> key >> value;

            db.seekg(0, std::ios::beg);
            db.clear();
            Record rec;
            std::streampos pos = db.tellg();
            bool found = false;
            while (db.read(reinterpret_cast<char*>(&rec), sizeof(Record))) {
                if (rec.active && std::string(rec.key) == key && rec.value == value) {
                    rec.active = false;
                    db.seekp(pos);
                    db.write(reinterpret_cast<const char*>(&rec), sizeof(Record));
                    db.flush();
                    found = true;
                    break;
                }
                pos = db.tellg();
            }
            if (found) db.clear();
        } else if (cmd == "find") {
            std::string key;
            iss >> key;

            std::vector<int> values;
            db.seekg(0, std::ios::beg);
            db.clear();
            Record rec;
            while (db.read(reinterpret_cast<char*>(&rec), sizeof(Record))) {
                if (rec.active && std::string(rec.key) == key) {
                    values.push_back(rec.value);
                }
            }

            std::sort(values.begin(), values.end());
            if (values.empty()) {
                std::cout << "null\n";
            } else {
                for (size_t j = 0; j < values.size(); ++j) {
                    if (j != 0) std::cout << ' ';
                    std::cout << values[j];
                }
                std::cout << '\n';
            }
        }
    }

    db.close();
    return 0;
}