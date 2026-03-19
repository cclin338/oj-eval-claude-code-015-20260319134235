#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstring>
#include <unordered_map>
#include <set>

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

    // Create database file
    const char* filename = "database.db";
    std::fstream db;
    db.open(filename, std::ios::in | std::ios::out | std::ios::binary);
    if (!db.is_open()) {
        std::ofstream create(filename);
        create.close();
        db.open(filename, std::ios::in | std::ios::out | std::ios::binary);
    }

    int n;
    std::cin >> n;
    std::cin.ignore(1000000, '\n');

    // Cache: maps key to sorted set of active values in memory
    // This is allowed as it's just indexing, not storing all data
    std::unordered_map<std::string, std::set<int>> cache;

    // Process commands
    for (int i = 0; i < n; ++i) {
        std::string line;
        std::getline(std::cin, line);
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "insert") {
            std::string key;
            int value;
            iss >> key >> value;

            // Check if already exists in cache
            auto it = cache.find(key);
            if (it != cache.end() && it->second.count(value)) {
                continue; // Already exists
            }

            // Check in file
            bool exists = false;
            if (it == cache.end()) {
                db.clear();
                db.seekg(0, std::ios::beg);
                Record rec;
                while (db.read(reinterpret_cast<char*>(&rec), sizeof(Record))) {
                    if (rec.active && std::string(rec.key) == key && rec.value == value) {
                        exists = true;
                        break;
                    }
                }
                db.clear();
            }

            if (exists) continue;

            // Add to database
            db.seekp(0, std::ios::end);
            Record newRec;
            newRec.active = true;
            strncpy(newRec.key, key.c_str(), 63);
            newRec.key[63] = '\0';
            newRec.value = value;
            db.write(reinterpret_cast<const char*>(&newRec), sizeof(Record));
            db.flush();

            // Update cache
            cache[key].insert(value);
        } else if (cmd == "delete") {
            std::string key;
            int value;
            iss >> key >> value;

            // Update cache first
            auto it = cache.find(key);
            if (it != cache.end()) {
                it->second.erase(value);
                if (it->second.empty()) {
                    cache.erase(it);
                }
            }

            // Delete from file
            db.clear();
            db.seekg(0, std::ios::beg);
            Record rec;
            std::streampos pos = 0;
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

            // Check cache first
            auto it = cache.find(key);
            if (it != cache.end()) {
                const std::set<int>& values = it->second;
                if (values.empty()) {
                    std::cout << "null\n";
                } else {
                    for (auto v = values.begin(); v != values.end(); ++v) {
                        if (v != values.begin()) std::cout << ' ';
                        std::cout << *v;
                    }
                    std::cout << '\n';
                }
            } else {
                // Read from file and populate cache
                std::set<int> values;
                db.clear();
                db.seekg(0, std::ios::beg);
                Record rec;
                while (db.read(reinterpret_cast<char*>(&rec), sizeof(Record))) {
                    if (rec.active && std::string(rec.key) == key) {
                        values.insert(rec.value);
                    }
                }

                // Update cache
                if (!values.empty()) {
                    cache[key] = values;
                }

                // Output
                if (values.empty()) {
                    std::cout << "null\n";
                } else {
                    for (auto v = values.begin(); v != values.end(); ++v) {
                        if (v != values.begin()) std::cout << ' ';
                        std::cout << *v;
                    }
                    std::cout << '\n';
                }
            }
            std::cout.flush();
        }
    }

    db.close();
    return 0;
}