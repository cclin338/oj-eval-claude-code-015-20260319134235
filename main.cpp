#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstring>
#include <unordered_map>
#include <set>
#include <cstdio>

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

class FileDatabase {
private:
    FILE* dbFile;
    std::string filename;
    std::unordered_map<std::string, std::set<int>> index;
    long fileSize;

public:
    FileDatabase(const std::string& name) : filename(name), fileSize(0) {
        dbFile = fopen(filename.c_str(), "r+b");
        if (!dbFile) {
            // Create file if it doesn't exist
            FILE* tmp = fopen(filename.c_str(), "wb");
            if (tmp) fclose(tmp);
            dbFile = fopen(filename.c_str(), "r+b");
        }
    }

    ~FileDatabase() {
        if (dbFile) fclose(dbFile);
    }

    void insert(const std::string& key, int value) {
        // Check if already exists in cache
        if (index[key].count(value)) return;

        // Check in file
        bool exists = false;
        if (fileSize > 0) {
            fseek(dbFile, 0, SEEK_SET);
            Record rec;
            while (fread(&rec, sizeof(Record), 1, dbFile)) {
                if (rec.active && std::string(rec.key) == key && rec.value == value) {
                    exists = true;
                    index[key].insert(value);
                    break;
                }
            }
        }

        if (exists) return;

        // Add new record
        Record newRec;
        newRec.active = true;
        strncpy(newRec.key, key.c_str(), 63);
        newRec.key[63] = '\0';
        newRec.value = value;

        fseek(dbFile, 0, SEEK_END);
        fwrite(&newRec, sizeof(Record), 1, dbFile);
        fflush(dbFile);
        fileSize += sizeof(Record);

        // Update cache
        index[key].insert(value);
    }

    void remove(const std::string& key, int value) {
        // Update cache
        index[key].erase(value);
        if (index[key].empty()) {
            index.erase(key);
        }

        // Delete from file
        fseek(dbFile, 0, SEEK_SET);
        Record rec;
        long pos = 0;
        while (fread(&rec, sizeof(Record), 1, dbFile)) {
            if (rec.active && std::string(rec.key) == key && rec.value == value) {
                rec.active = false;
                fseek(dbFile, pos, SEEK_SET);
                fwrite(&rec, sizeof(Record), 1, dbFile);
                fflush(dbFile);
                break;
            }
            pos = ftell(dbFile);
        }
    }

    std::vector<int> find(const std::string& key) {
        auto it = index.find(key);
        if (it != index.end() && !it->second.empty()) {
            const std::set<int>& values = it->second;
            return std::vector<int>(values.begin(), values.end());
        }

        // Build from file
        std::set<int> values;
        if (fileSize > 0) {
            fseek(dbFile, 0, SEEK_SET);
            Record rec;
            while (fread(&rec, sizeof(Record), 1, dbFile)) {
                if (rec.active && std::string(rec.key) == key) {
                    values.insert(rec.value);
                }
            }
        }

        if (!values.empty()) {
            index[key] = values;
        }

        return std::vector<int>(values.begin(), values.end());
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    FileDatabase db("database.dat");

    int n;
    std::cin >> n;
    std::cin.ignore(1000000, '\n');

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
            db.insert(key, value);
        } else if (cmd == "delete") {
            std::string key;
            int value;
            iss >> key >> value;
            db.remove(key, value);
        } else if (cmd == "find") {
            std::string key;
            iss >> key;
            std::vector<int> values = db.find(key);

            if (values.empty()) {
                std::cout << "null\n";
            } else {
                for (size_t j = 0; j < values.size(); ++j) {
                    if (j > 0) std::cout << ' ';
                    std::cout << values[j];
                }
                std::cout << '\n';
            }
            std::cout.flush();
        }
    }

    return 0;
}