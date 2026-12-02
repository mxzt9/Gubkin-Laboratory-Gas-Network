#include <cstdlib>
#include <format>
#include <chrono>
#include <array>
#include <queue>
#include <algorithm>
#include <limits>


#include "utils.hpp"

namespace Output {
    void clearConsole() {
        std::system("cls");
    }

    void Message(const std::string& message, const std::string& prefix) {
        std::cout << prefix << message;
    }

    void Error(const std::string& message) {
        Message(message, "[*] Ошибка: ");
    }

    void Warning(const std::string& message) {
        Message(message, "[!] Внимание: ");
    }

    void Success(const std::string& message) {
        Message(message, "[+] Успех: ");
    }

    void Info(const std::string& message) {
        Message(message, "[@] Информация: ");
    }
}

namespace Input {
    std::string String(const std::string& prompt, const std::string& default_value) {
        std::cout << prompt;

        if (!default_value.empty()) {
            std::cout << " [значение по умолчанию: " << default_value << "]";
        }

        std::cout << ": ";

        std::string value;
        if (!std::getline(std::cin, value)) {
            throw Command::Exit;
        }
        std::cerr << value << '\n';

        if (value == "exit" || value == "Exit" || value == "EXIT") {
            throw Command::Exit;
        }

        return value.empty() ? default_value : value;
    }

    int Int(const std::string& prompt, int min, int max, int default_value) {
        while (true) {
            std::string text = String(std::format("{} (от {} до {})", prompt, min, max), default_value == -1 ? "" : std::to_string(default_value));

            std::istringstream stream(text);
            int value;

            if (!(stream >> value) || !(stream >> std::ws).eof()) {
                Output::Error("Введите корректное число.\n");
                continue;
            }

            if (value < min || value > max) {
                Output::Error("Введите число в допустимом диапазоне.\n");
                continue;
            }

            return value;
        }
    }

    bool Bool(const std::string& prompt, bool default_value) {
        while (true) {
            std::string value = String(prompt + " (y/n)", default_value ? "y" : "n");

            if (value == "y" || value == "Y") return true;
            if (value == "n" || value == "N") return false;

            Output::Error("Введите y или n.\n");
        }
    }

    void Pause() {
        std::cout << "Нажмите Enter для продолжения: ";

        std::string value;
        if (!std::getline(std::cin, value)) {
            throw Command::Exit;
        }

        std::cerr << value << '\n';
    }

    std::set<int> Subset(const std::set<int>& all) {
        std::set<int> result;

        while (true) {
            int id = Input::Int("Вводите ID через enter, 0 - выход", 0, std::numeric_limits<int>::max());

            if (id == 0) return result;
            if (all.contains(id)) {
                result.emplace(id);
            }
        }
    }
}

std::unordered_map<int, int> bellmanFord(int vertex_count, const std::vector<std::array<int, 3>>& edges, int start_id, std::unordered_map<int, int>& previous) {
    std::unordered_map<int, int> distances{{start_id, 0}};
    previous.clear();

    for (int i = 1; i < vertex_count; i++) {
        bool changed = false;

        for (const auto& [from_id, to_id, weight] : edges) {
            if (!distances.contains(from_id)) continue;

            const int current_distance = distances.at(from_id);
            if (weight > std::numeric_limits<int>::max() - current_distance) continue;

            const int new_distance = current_distance + weight;
            if (distances.contains(to_id) && new_distance >= distances.at(to_id)) continue;

            distances[to_id] = new_distance;
            previous[to_id] = from_id;
            changed = true;
        }

        if (!changed) break;
    }

    return distances;
}

long long edmondsKarp(const Graph& graph, int source, int sink) {
    if (source == sink) return 0;

    const int vertex_count = graph.vertex_count;
    std::vector<std::vector<long long>> residual_capacity(vertex_count, std::vector<long long>(vertex_count));

    for (const auto& [from, to, capacity] : graph.edges) residual_capacity[from][to] += capacity;

    long long max_flow = 0;

    while (true) {
        std::vector<int> previous(vertex_count, -1);
        std::queue<int> queue;
        queue.push(source);
        previous[source] = source;

        while (!queue.empty() && previous[sink] == -1) {
            const int from = queue.front();
            queue.pop();

            for (int to = 0; to < vertex_count; to++) {
                if (previous[to] != -1 || residual_capacity[from][to] <= 0) continue;
                previous[to] = from;
                queue.push(to);
            }
        }

        if (previous[sink] == -1) break;

        long long path_flow = std::numeric_limits<long long>::max();

        for (int to = sink; to != source; to = previous[to]) {
            path_flow = std::min(path_flow, residual_capacity[previous[to]][to]);
        }

        for (int to = sink; to != source; to = previous[to]) {
            const int from = previous[to];
            residual_capacity[from][to] -= path_flow;
            residual_capacity[to][from] += path_flow;
        }

        max_flow += path_flow;
    }

    return max_flow;
}

std::string getTimestamp() {
    return std::format("{:%d_%m_%Y_%H_%M_%OS}", std::chrono::system_clock::now());
}
