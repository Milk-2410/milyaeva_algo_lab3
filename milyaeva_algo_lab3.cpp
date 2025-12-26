#include <iostream>
#include <fstream>
#include <map>
#include <set>
#include <vector>
#include <list>
#include <limits>
#include <queue>
#include <algorithm>

using namespace std;

struct Pipe {
    int id;
    char name[100];
    float length;
    int diameter;
    bool repair;
    bool used;  // Флаг использования в сети
};

struct CS {
    int id;
    char name[100];
    int total;
    int working;

    double getPercent() {
        if (total == 0) return 0;
        return 100.0 * (total - working) / total;
    }
};

// Структура для соединения
struct Connection {
    int pipe_id;
    int cs_in;   // КС входа
    int cs_out;  // КС выхода
};

map<int, Pipe> pipes;
map<int, CS> stations;
map<int, vector<Connection>> network;  // Граф: cs_id -> список исходящих соединений
vector<int> available_diameters = { 500, 700, 1000, 1400 };
int pipe_next_id = 1;
int cs_next_id = 1;
ofstream logfile("log.txt", ios::app);

int InputInt(string text = "") {
    int n;
    if (!text.empty()) cout << text;
    while (!(cin >> n)) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Insert a number, please! ";
    }
    cin.ignore(1000, '\n');
    return n;
}

float InputFloat(string text = "") {
    float n;
    if (!text.empty()) cout << text;
    while (!(cin >> n)) {
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Insert a number, please!";
    }
    cin.ignore(1000, '\n');
    return n;
}

void AddPipe() {
    Pipe p;
    p.id = pipe_next_id++;
    p.used = false;

    cout << "\nPipe id " << p.id << endl;
    cout << "Name: ";
    cin.getline(p.name, 100);

    while (true) {
        p.length = InputFloat("Length (km): ");
        if (p.length >= 0.75) break;
        cout << "Too short!\n";
    }

    while (true) {
        p.diameter = InputInt("Dia (mm): ");
        if (p.diameter >= 30) break;
        cout << "Too narrow!\n";
    }

    p.repair = InputInt("Repair (0/1): ");

    pipes[p.id] = p;
    logfile << "The pipe is added " << p.id << endl;
    cout << "[LOG] The pipe is added " << p.id << endl;
}

void AddCS() {
    CS cs;
    cs.id = cs_next_id++;

    cout << "\nCS id" << cs.id << endl;
    cout << "Name: ";
    cin.getline(cs.name, 100);

    cs.total = InputInt("All shops: ");

    while (true) {
        cs.working = InputInt("Working shops: ");
        if (cs.working >= 0 && cs.working <= cs.total) break;
        cout << "It can`t be real\n";
    }

    stations[cs.id] = cs;
    logfile << "The CS is added" << cs.id << endl;
    cout << "[LOG] The CS is added" << cs.id << endl;
}

void ShowAll() {
    cout << "\n----- Pipes ------";
    if (pipes.empty()) cout << "\nNothing :(";
    for (auto& p : pipes) {
        cout << "\nid: " << p.second.id << " | " << p.second.name
            << " | Length: " << p.second.length << " km"
            << " | Dia: " << p.second.diameter << " mm"
            << " | Repair: " << p.second.repair
            << " | Used: " << (p.second.used ? "Yes" : "No");
    }

    cout << "\n\n---- CS ----";
    if (stations.empty()) cout << "\nNothing :(";
    for (auto& s : stations) {
        cout << "\nid: " << s.second.id << " | " << s.second.name
            << " | Shops: " << s.second.working << "/" << s.second.total
            << " | Vacant: " << s.second.getPercent() << "%";
    }

    cout << "\n\n---- Network ----";
    if (network.empty()) cout << "\nNo connections";
    for (auto& node : network) {
        cout << "\nCS " << node.first << " (" << stations[node.first].name << ") -> ";
        if (node.second.empty()) {
            cout << "No connections";
        }
        else {
            for (auto& conn : node.second) {
                cout << "\n  Pipe " << conn.pipe_id << " (d=" << pipes[conn.pipe_id].diameter
                    << ") -> CS " << conn.cs_out << " (" << stations[conn.cs_out].name << ")";
            }
        }
    }
}

set<int> FindPipes() {
    set<int> result;
    cout << "\n1.By name\n2.By repairment\n3.By free pipes\n";
    int choice = InputInt("Choice: ");

    if (choice == 1) {
        cout << "Name: ";
        char search_name[100];
        cin.getline(search_name, 100);

        for (auto& p : pipes) {
            bool found = false;
            for (int i = 0; p.second.name[i] != '\0'; i++) {
                bool match = true;
                for (int j = 0; search_name[j] != '\0'; j++) {
                    if (p.second.name[i + j] != search_name[j]) {
                        match = false;
                        break;
                    }
                }
                if (match) {
                    found = true;
                    break;
                }
            }
            if (found) result.insert(p.first);
        }
        cout << "[LOG] The pipes found: " << result.size() << endl;
    }
    else if (choice == 2) {
        bool status = InputInt("Status (0-works, 1-in repairing): ");
        for (auto& p : pipes) {
            if (p.second.repair == status) {
                result.insert(p.first);
            }
        }
        cout << "[LOG] The CS found: " << result.size() << endl;
    }
    else if (choice == 3) {
        for (auto& p : pipes) {
            if (!p.second.used && !p.second.repair) {
                result.insert(p.first);
            }
        }
        cout << "[LOG] Free pipes found: " << result.size() << endl;
    }
    return result;
}

set<int> FindCS() {
    set<int> result;
    cout << "\n1. By name\n2. By %\n";
    int choice = InputInt("Choice: ");

    if (choice == 1) {
        cout << "Name: ";
        char search_name[100];
        cin.getline(search_name, 100);

        for (auto& s : stations) {
            bool found = false;
            for (int i = 0; s.second.name[i] != '\0'; i++) {
                bool match = true;
                for (int j = 0; search_name[j] != '\0'; j++) {
                    if (s.second.name[i + j] != search_name[j]) {
                        match = false;
                        break;
                    }
                }
                if (match) {
                    found = true;
                    break;
                }
            }
            if (found) result.insert(s.first);
        }
        cout << "[LOG] The CS found: " << result.size() << endl;
    }
    else if (choice == 2) {
        double percent = InputFloat("Min %: ");
        for (auto& s : stations) {
            if (s.second.getPercent() >= percent) {
                result.insert(s.first);
            }
        }
        cout << "[LOG] The CS found: " << result.size() << endl;
    }
    return result;
}

void BatchEdit() {
    set<int> found = FindPipes();
    if (found.empty()) {
        cout << "Nothing was found :(\n";
        return;
    }

    cout << "\nFound: " << found.size() << " pipes\n";
    set<int> selected;

    cout << "1. All\n2. Choose\n";
    if (InputInt("Choice: ") == 1) {
        selected = found;
    }
    else {
        cout << "id through the gap (0 to end):\n";
        while (true) {
            int id = InputInt();
            if (id == 0) break;
            if (found.count(id)) selected.insert(id);
        }
    }

    if (selected.empty()) return;

    cout << "1. Repairing\n2. Length\n3. Name\n";
    int choice = InputInt("Choice: ");

    if (choice == 1) {
        bool status = InputInt("New status (0/1): ");
        for (int id : selected) {
            pipes[id].repair = status;
            // Если трубу пометили как ремонт, разъединяем ее
            if (status) {
                pipes[id].used = false;
                // Удаляем соединения с этой трубой
                for (auto& node : network) {
                    auto& connections = node.second;
                    connections.erase(
                        remove_if(connections.begin(), connections.end(),
                            [id](const Connection& conn) { return conn.pipe_id == id; }),
                        connections.end()
                    );
                }
            }
        }
        cout << "[LOG] The pipes edited: " << selected.size() << endl;
    }
    else if (choice == 2) {
        float len;
        while (true) {
            len = InputFloat("New length: ");
            if (len >= 0.75) break;
            cout << "Too short!\n";
        }
        for (int id : selected) pipes[id].length = len;
        cout << "[LOG] The pipes edited: " << selected.size() << endl;
    }
    else if (choice == 3) {
        cout << "New name: ";
        char new_name[100];
        cin.getline(new_name, 100);
        for (int id : selected) {
            int i = 0;
            while (new_name[i] != '\0' && i < 99) {
                pipes[id].name[i] = new_name[i];
                i++;
            }
            pipes[id].name[i] = '\0';
        }
        cout << "[LOG] The pipes edited: " << selected.size() << endl;
    }
}

// Функция для соединения КС трубой
void ConnectCS() {
    cout << "\n--- Connect CS ---\n";

    int cs_in = InputInt("CS input id: ");
    if (!stations.count(cs_in)) {
        cout << "CS input not found!\n";
        return;
    }

    int cs_out = InputInt("CS output id: ");
    if (!stations.count(cs_out)) {
        cout << "CS output not found!\n";
        return;
    }

    if (cs_in == cs_out) {
        cout << "Cannot connect CS to itself!\n";
        return;
    }

    // Проверка на существующее соединение
    if (network.count(cs_in)) {
        for (auto& conn : network[cs_in]) {
            if (conn.cs_out == cs_out) {
                cout << "Connection already exists!\n";
                return;
            }
        }
    }

    cout << "Available diameters: ";
    for (int d : available_diameters) cout << d << " ";
    cout << endl;

    int diameter = InputInt("Pipe diameter: ");

    // Проверка допустимого диаметра
    if (find(available_diameters.begin(), available_diameters.end(), diameter) == available_diameters.end()) {
        cout << "Invalid diameter! Use one of: ";
        for (int d : available_diameters) cout << d << " ";
        cout << endl;
        return;
    }

    // Поиск свободной трубы нужного диаметра
    int pipe_id = -1;
    for (auto& p : pipes) {
        if (!p.second.used && !p.second.repair && p.second.diameter == diameter) {
            pipe_id = p.first;
            break;
        }
    }

    // Если не нашли свободную трубу
    if (pipe_id == -1) {
        cout << "No free pipe with diameter " << diameter << " found.\n";
        cout << "Create new pipe? (1/0): ";
        if (InputInt() == 1) {
            AddPipe();
            pipe_id = pipe_next_id - 1;  // ID только что созданной трубы
        }
        else {
            return;
        }
    }

    // Создаем соединение
    Connection conn;
    conn.pipe_id = pipe_id;
    conn.cs_in = cs_in;
    conn.cs_out = cs_out;

    // Добавляем в сеть
    network[cs_in].push_back(conn);

    // Помечаем трубу как использованную
    pipes[pipe_id].used = true;

    cout << "[LOG] Connected CS " << cs_in << " -> CS " << cs_out
        << " with pipe " << pipe_id << endl;
}

// Функция для удаления соединения
void DisconnectCS() {
    cout << "\n--- Disconnect CS ---\n";

    int cs_in = InputInt("CS input id: ");
    if (!network.count(cs_in) || network[cs_in].empty()) {
        cout << "No connections from this CS!\n";
        return;
    }

    cout << "Connections from CS " << cs_in << ":\n";
    for (size_t i = 0; i < network[cs_in].size(); i++) {
        cout << i + 1 << ". Pipe " << network[cs_in][i].pipe_id
            << " -> CS " << network[cs_in][i].cs_out << endl;
    }

    int choice = InputInt("Select connection to remove (0 to cancel): ");
    if (choice > 0 && choice <= (int)network[cs_in].size()) {
        int pipe_id = network[cs_in][choice - 1].pipe_id;
        pipes[pipe_id].used = false;  // Освобождаем трубу
        network[cs_in].erase(network[cs_in].begin() + choice - 1);
        cout << "[LOG] Connection removed, pipe " << pipe_id << " is now free\n";

        // Удаляем узел если соединений больше нет
        if (network[cs_in].empty()) {
            network.erase(cs_in);
        }
    }
}

// Топологическая сортировка (алгоритм Кана)
void TopologicalSort() {
    cout << "\n--- Topological Sort ---\n";

    if (network.empty()) {
        cout << "It`s empty!\n";
        return;
    }

    // Вычисляем полустепени захода для всех вершин
    map<int, int> in_degree;

    // Инициализируем все КС
    for (auto& s : stations) {
        in_degree[s.first] = 0;
    }

    // Подсчитываем полустепени захода
    for (auto& node : network) {
        for (auto& conn : node.second) {
            in_degree[conn.cs_out]++;
        }
    }

    // Очередь вершин с нулевой полустепенью захода
    queue<int> zero_in_degree;
    for (auto& node : in_degree) {
        if (node.second == 0) {
            zero_in_degree.push(node.first);
        }
    }

    vector<int> sorted_order;

    while (!zero_in_degree.empty()) {
        int current = zero_in_degree.front();
        zero_in_degree.pop();
        sorted_order.push_back(current);

        // Уменьшаем полустепени захода для соседей
        if (network.count(current)) {
            for (auto& conn : network[current]) {
                in_degree[conn.cs_out]--;
                if (in_degree[conn.cs_out] == 0) {
                    zero_in_degree.push(conn.cs_out);
                }
            }
        }
    }

    // Проверка на циклы
    if (sorted_order.size() != stations.size()) {
        cout << "Graph has cycles! Cannot perform topological sort.\n";
        cout << "Partial order (only acyclic part):\n";
    }
    else {
        cout << "Topological order of CS:\n";
    }

    for (size_t i = 0; i < sorted_order.size(); i++) {
        cout << i + 1 << ". CS " << sorted_order[i] << " ("
            << stations[sorted_order[i]].name << ")\n";
    }

    if (sorted_order.size() != stations.size()) {
        cout << "\nCS in cycles (not sorted):\n";
        for (auto& s : stations) {
            if (find(sorted_order.begin(), sorted_order.end(), s.first) == sorted_order.end()) {
                cout << "CS " << s.first << " (" << s.second.name << ")\n";
            }
        }
    }
}

void Save() {
    char filename[100];
    cout << "File`s name: ";
    cin.getline(filename, 100);

    ofstream f(filename);

    // Сохраняем трубы
    f << pipes.size() << endl;
    for (auto& p : pipes) {
        f << p.second.id << endl << p.second.name << endl
            << p.second.length << endl << p.second.diameter << endl
            << p.second.repair << endl << p.second.used << endl;
    }

    // Сохраняем КС
    f << stations.size() << endl;
    for (auto& s : stations) {
        f << s.second.id << endl << s.second.name << endl
            << s.second.total << endl << s.second.working << endl;
    }

    // Сохраняем сеть (соединения)
    f << network.size() << endl;
    for (auto& node : network) {
        f << node.first << endl << node.second.size() << endl;
        for (auto& conn : node.second) {
            f << conn.pipe_id << endl << conn.cs_in << endl << conn.cs_out << endl;
        }
    }

    f.close();
    cout << "[LOG] Saved in " << filename << endl;
}

void Load() {
    char filename[100];
    cout << "File`s name: ";
    cin.getline(filename, 100);

    ifstream f(filename);
    if (!f) {
        cout << "No such files :(\n";
        return;
    }

    pipes.clear();
    stations.clear();
    network.clear();
    pipe_next_id = 1;
    cs_next_id = 1;

    // Загружаем трубы
    int count;
    f >> count;
    for (int i = 0; i < count; i++) {
        Pipe p;
        f >> p.id;
        f.ignore();
        f.getline(p.name, 100);
        f >> p.length >> p.diameter >> p.repair >> p.used;
        pipes[p.id] = p;
        if (p.id >= pipe_next_id) pipe_next_id = p.id + 1;
    }

    // Загружаем КС
    f >> count;
    for (int i = 0; i < count; i++) {
        CS cs;
        f >> cs.id;
        f.ignore();
        f.getline(cs.name, 100);
        f >> cs.total >> cs.working;
        stations[cs.id] = cs;
        if (cs.id >= cs_next_id) cs_next_id = cs.id + 1;
    }

    // Загружаем сеть
    f >> count;
    for (int i = 0; i < count; i++) {
        int cs_id, conn_count;
        f >> cs_id >> conn_count;
        vector<Connection> connections;
        for (int j = 0; j < conn_count; j++) {
            Connection conn;
            f >> conn.pipe_id >> conn.cs_in >> conn.cs_out;
            connections.push_back(conn);
        }
        network[cs_id] = connections;
    }

    f.close();
    cout << "[LOG] Loaded from " << filename << endl;
}

int main() {
    logfile << "Start" << endl;
    cout << "[LOG] Start" << endl;

    while (true) {
        cout<< "\n1. Add a pipe\n"
            << "2. Add a CS\n"
            << "3. Show all\n"
            << "4. Find a pipe\n"
            << "5. Find a CS\n"
            << "6. Package editing\n"
            << "7. Edit a pipe\n"
            << "8. Edit a CS\n"
            << "9. Remove a pipe\n"
            << "10. Remove a CS\n"
            << "11. Connect CS\n"
            << "12. Disconnect CS\n"
            << "13. Topological sort\n"
            << "14. Save\n"
            << "15. Load\n"
            << "0. Exit\n"
            << "Choice: ";

        int choice = InputInt();

        switch (choice) {
        case 1: AddPipe(); break;
        case 2: AddCS(); break;
        case 3: ShowAll(); break;
        case 4: {
            set<int> r = FindPipes();
            cout << "Found: " << r.size() << endl;
            break;
        }
        case 5: {
            set<int> r = FindCS();
            cout << "Found: " << r.size() << endl;
            break;
        }
        case 6: BatchEdit(); break;
        case 7: {
            int id = InputInt("Pipe`s id: ");
            if (pipes.count(id)) {
                cout << "1. Change repair status\n2. Change length\n3. Change name\n";
                int edit_choice = InputInt("Choice: ");
                if (edit_choice == 1) {
                    pipes[id].repair = InputInt("New status (0/1): ");
                    if (pipes[id].repair) {
                        pipes[id].used = false;
                        // Удаляем соединения с этой трубой
                        for (auto& node : network) {
                            auto& connections = node.second;
                            connections.erase(
                                remove_if(connections.begin(), connections.end(),
                                    [id](const Connection& conn) { return conn.pipe_id == id; }),
                                connections.end()
                            );
                        }
                    }
                }
                else if (edit_choice == 2) {
                    float len;
                    while (true) {
                        len = InputFloat("New length: ");
                        if (len >= 0.75) break;
                        cout << "Too short!\n";
                    }
                    pipes[id].length = len;
                }
                else if (edit_choice == 3) {
                    cout << "New name: ";
                    char new_name[100];
                    cin.getline(new_name, 100);
                    int i = 0;
                    while (new_name[i] != '\0' && i < 99) {
                        pipes[id].name[i] = new_name[i];
                        i++;
                    }
                    pipes[id].name[i] = '\0';
                }
                cout << "[LOG] The pipe was edited " << id << endl;
            }
            else cout << "Not found\n";
            break;
        }
        case 8: {
            int id = InputInt("CS ID: ");
            if (stations.count(id)) {
                cout << "1. Change working shops\n2. Change total shops\n3. Change name\n";
                int edit_choice = InputInt("Choice: ");
                if (edit_choice == 1) {
                    int new_working;
                    while (true) {
                        new_working = InputInt("New working shops: ");
                        if (new_working >= 0 && new_working <= stations[id].total) break;
                        cout << "Invalid number!\n";
                    }
                    stations[id].working = new_working;
                }
                else if (edit_choice == 2) {
                    int new_total = InputInt("New total shops: ");
                    stations[id].total = new_total;
                    if (stations[id].working > new_total) {
                        stations[id].working = new_total;
                    }
                }
                else if (edit_choice == 3) {
                    cout << "New name: ";
                    char new_name[100];
                    cin.getline(new_name, 100);
                    int i = 0;
                    while (new_name[i] != '\0' && i < 99) {
                        stations[id].name[i] = new_name[i];
                        i++;
                    }
                    stations[id].name[i] = '\0';
                }
                cout << "[LOG] The CS was edited " << id << endl;
            }
            else cout << "Not found\n";
            break;
        }
        case 9: {
            int id = InputInt("Pipe`s id: ");
            if (pipes.erase(id)) {
                // Удаляем соединения с этой трубой
                for (auto& node : network) {
                    auto& connections = node.second;
                    connections.erase(
                        remove_if(connections.begin(), connections.end(),
                            [id](const Connection& conn) { return conn.pipe_id == id; }),
                        connections.end()
                    );
                }
                // Удаляем пустые узлы
                for (auto it = network.begin(); it != network.end(); ) {
                    if (it->second.empty()) {
                        it = network.erase(it);
                    }
                    else {
                        ++it;
                    }
                }
                cout << "[LOG] The pipe was removed " << id << endl;
            }
            else cout << "Not found\n";
            break;
        }
        case 10: {
            int id = InputInt("CS id: ");
            if (stations.erase(id)) {
                // Удаляем все соединения с этой КС
                network.erase(id);  // Удаляем исходящие соединения
                // Удаляем входящие соединения
                for (auto& node : network) {
                    auto& connections = node.second;
                    connections.erase(
                        remove_if(connections.begin(), connections.end(),
                            [id](const Connection& conn) { return conn.cs_out == id; }),
                        connections.end()
                    );
                }
                // Освобождаем трубы
                for (auto& node : network) {
                    for (auto& conn : node.second) {
                        pipes[conn.pipe_id].used = true;  // Они все еще используются
                    }
                }
                // Удаляем пустые узлы
                for (auto it = network.begin(); it != network.end(); ) {
                    if (it->second.empty()) {
                        it = network.erase(it);
                    }
                    else {
                        ++it;
                    }
                }
                cout << "[LOG] The CS was removed " << id << endl;
            }
            else cout << "Not found\n";
            break;
        }
        case 11: ConnectCS(); break;
        case 12: DisconnectCS(); break;
        case 13: TopologicalSort(); break;
        case 14: Save(); break;
        case 15: Load(); break;
        case 0:
            cout << "[LOG] Exit" << endl;
            logfile.close();
            return 0;
        default: cout << "Error!\n";
        }
    }
}