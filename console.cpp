#include <algorithm>
#include <string>
#include <cstddef>
#include <climits>
#include <limits>
#include <iostream>
#include <format>

#include "console.hpp"
#include "pipe.hpp"
#include "cstation.hpp"
#include "utils.hpp"



void Console::printMenu() const {
    for (std::size_t i = 0; i != mainMenuItems.size(); ++i) {
        Output::Message(std::format("{:<4}{}\n", i + 1, mainMenuItems[i]));
    }

    Output::Message(std::format("{:<4}{}\n", "0", "Выход"));
}

void Console::printNetworkMenu() const {
    for (std::size_t i = 0; i != searchMenuItems.size(); ++i) {
        Output::Message(std::format("{:<4}{}\n", i + 1, searchMenuItems[i]));
    }

    Output::Message(std::format("{:<4}{}\n", "0", "Назад"));
}

void Console::printSearchMenu() const {
    std::cout << '\n';

    for (std::size_t i = 0; i != searchInSubsetMenuItems.size(); ++i) {
        Output::Message(std::format("{:<4}{}\n", i + 1, searchInSubsetMenuItems[i]));
    }

    Output::Message(std::format("{:<4}{}\n", "0", "Назад"));
}

void Console::handlePrintNetwork() {
    network.print();

    printNetworkMenu();

    int action = Input::Int("Выбор", 0, static_cast<int>(searchMenuItems.size()));
    Output::clearConsole();

    switch (action) {
        case 1: {
            handleSearchPipesByName();
            break;
        }
        case 2: {
            handleSearchPipesByRepair();
            break;
        }
        case 3: {
            handleSearchCStationsByName();
            break;
        }
        case 4: {
            handleSearchCStationsByActive();
            break;
        }
        case 0:
            return;
        default: {
            Output::Error("Нет такого пункта меню.\n");
            break;
        }
    }
    Input::Pause();
};

void Console::handlePipeSearchResult(const std::set<int>& ids) {
    Pipe::printTableHeader();
    
    for (const auto id : ids) {
        std::cout << network.get_pipe_by_id(id);
    }

    printSearchMenu();

    int action = Input::Int("Выбор", 0, static_cast<int>(searchInSubsetMenuItems.size()));

    std::set<int> selected;

    if (action == 0) return;
    if (action == 1 || action == 2)
        selected = ids;
    if (action == 3 || action == 4)
        selected = Input::Subset(ids);

    switch (action) {
        case 1:
        case 3: {
            const bool new_repair = Input::Bool("В ремонте?", false);

            if (network.editPipe(selected, new_repair)) {
                Output::Success(std::string("Все трубы смогли получить новый статус ремонта: ") + (new_repair ? "yes.\n" : "no.\n"));
                return;
            }
            Output::Error("Не удалось отредактировать трубы.\n");

            break;
        }
        case 2:
        case 4: {
            if (network.deletePipe(selected)) {
                Output::Success("Все трубы были успешно удалены.\n");
                return;
            }
            Output::Error("Не удалось удалить трубы.\n");
            break;
        }
        default:
            break;
    }

    
}

void Console::handleCStationSearchResult(const std::set<int>& ids) {
    CStation::printTableHeader();

    for (const auto id : ids) {
        std::cout << network.get_station_by_id(id);
    }

    printSearchMenu();

    int action = Input::Int("Выбор", 0, static_cast<int>(searchInSubsetMenuItems.size()));

    std::set<int> selected;

    if (action == 0) return;
    if (action == 1 || action == 2) selected = ids;
    if (action == 3 || action == 4) selected = Input::Subset(ids);

    switch (action) {
        case 1:
        case 3: {
            const int new_active_unit_amount = Input::Int("Количество цехов в работе", 0, std::numeric_limits<int>::max(), 0);

            if (network.editCStation(selected, new_active_unit_amount)) {
                Output::Success("Всем КС было успешно выставлено кол-во активных цехов: " + std::to_string(new_active_unit_amount) + ".\n");
                return;
            }

            Output::Error("Не удалось отредактировать КС, скорее всего некорректно введено число активных цехов.\n");
            break;
        }
        case 2:
        case 4: {
            if (network.deleteCStation(selected)) {
                Output::Success("Все КС были успешно удалены.\n");
                return;
            }

            Output::Error("Не удалось удалить КС.\n");
            break;
        }
        default:
            break;
    }
}

void Console::handleCreatePipe() {
    Pipe pipe;
    std::cin >> pipe;

    if (network.createPipe(pipe)) {
        Output::Success("Труба добавлена.\n");
        return;
    }

    Output::Error("Не удалось добавить трубу.\n");
};

void Console::handleCreateCStation() {
    CStation station;
    std::cin >> station;

    if (network.createCStation(station)) {
        Output::Success("КС добавлена.\n");
        return;
    }

    Output::Error("Не удалось добавить КС.\n");
};

// Поиск по фильтрам
void Console::handleSearchPipesByName() {
    std::string name = Input::String("Название трубы");
    const auto result = network.searchPipesByName(name);

    if (result.empty()) {
        Output::Warning("Трубы с таким именем не найдены.\n");
        return;
    }

    handlePipeSearchResult(result);
}

void Console::handleSearchCStationsByName() {
    std::string name = Input::String("Название КС");
    const auto result = network.searchCStationsByName(name);

    if (result.empty()) {
        Output::Warning("КС с таким именем не найдены.\n");
        return;
    }

    handleCStationSearchResult(result);
}


void Console::handleSearchPipesByRepair() {
    bool repair = Input::Bool("В ремонте?", false);
    const auto result = network.searchPipesByRepair(repair);

    if (result.empty()) {
        Output::Warning("Трубы с таким статусом ремонта не найдены.\n");
        return;
    }

    handlePipeSearchResult(result);
}

void Console::handleSearchCStationsByActive() {
    std::string comparison;

    while (true) {
        comparison = Input::String("Знак сравнения (<, <=, =, >=, >)", ">");

        if (comparison == "<" || comparison == "<=" || comparison == "=" || comparison == ">=" || comparison == ">") {
            break;
        }

        Output::Error("Введите <, <=, =, >= или >.\n");
    }

    int ratio = Input::Int("Процент активных цехов", 0, 100, 50);
    const auto result = network.searchCStationsByActive(comparison, ratio);

    if (result.empty()) {
        Output::Warning("КС с таким процентом активных цехов не найдены.\n");
        return;
    }

    handleCStationSearchResult(result);
}

// Редактирование
void Console::handleEditPipe() {
    // Проверка на наличие труб
    if (network.emptyPipes()) {
        Output::Warning("Нет труб для редактирования.\n");
        return;
    }

    const auto ids = Input::Set<int>("ID труб через пробел");
    const bool new_repair = Input::Bool("В ремонте?", false);

    if (network.editPipe(ids, new_repair)) {
        Output::Success(std::string("Все трубы смогли получить новый статус ремонта: ") + (new_repair ? "yes.\n" : "no.\n"));
        return;
    };

    Output::Error("Не удалось отредактировать трубы.\n");
}


void Console::handleEditCStation() {
    // Проверка на наличие КС
    if (network.emptyCStations()) {
        Output::Warning("Нет КС для редактирования.\n");
        return;
    }

    const auto ids = Input::Set<int>("ID КС через пробел");
    const int new_active_unit_amount = Input::Int("Количество цехов в работе", 0, std::numeric_limits<int>::max(), 0);

    if (network.editCStation(ids, new_active_unit_amount)) {
        Output::Success("Всем КС было успешно выставленно кол-во активных цехов: " + std::to_string(new_active_unit_amount) + ".\n");
        return;
    };

    Output::Error("Не удалось отредактировать КС, скорее всего некорректно введено число активных цехов.\n");
}

void Console::handleDeletePipe() {
    // Проверка на наличие труб
    if (network.emptyPipes()) {
        Output::Warning("Нет труб для удаления.\n");
        return;
    }

    const auto ids = Input::Set<int>("ID труб через пробел");

    if (network.deletePipe(ids)) {
        Output::Success("Все трубы были успешно удалены.\n");
        return;
    }

    Output::Error("Не удалось удалить трубы.\n");
}

void Console::handleDeleteCStation() {
    // Проверка на наличие КС
    if (network.emptyCStations()) {
        Output::Warning("Нет КС для удаления.\n");
        return;
    }

    const auto ids = Input::Set<int>("ID КС через пробел");

    if (network.deleteCStation(ids)) {
        Output::Success("Все КС были успешно удалены.\n");
        return;
    }

    Output::Error("Не удалось удалить КС.\n");
}


void Console::handleSave() {
    while (true) {
        const auto path = Input::String("Путь к файлу сети", "data/network_" + getTimestamp() + ".txt");

        if (network.save(path)) {
            Output::Success("Трубы и КС сохранены в " + path + "\n");
            return;
        }

        Output::Error("Не удалось сохранить сеть. Проверьте путь и доступ к файлу.\n");
    }
}

void Console::handleLoad() {
    while (true) {
        const auto path = Input::String("Путь к файлу сети");

        if (network.load(path)) {
            Output::Success("Текущая сеть заменена данными из " + path + "\n");
            return;
        }

        Output::Error("Проверьте путь и формат файла. Текущая сеть не изменена.\n");
    }
}

void Console::handleConnectPipe() {
    const int diameter = Input::Int("Диаметр (мм)", 1, std::numeric_limits<int>::max(), 500);
    int targetPipe_id = network.findTargetPipe(diameter);

    if (targetPipe_id == - 1) {
        Output::Warning("Трубы с таким диаметром не нашлось\n");
        bool choice = Input::Bool("Хотите создать трубу с таким диаметром?");
    
        if (!choice) return;
        
        int length = Input::Int("Длина (км)", 1, std::numeric_limits<int>::max(), 100);
        std::string name = Input::String("Название", "Pipe");
        bool repair = Input::Bool("В ремонте?", false);
        
        Pipe pipe = {diameter, length, name, repair};
        targetPipe_id = pipe.get_id();
        network.createPipe(pipe);
    }
    
    const int CStationOut_id = Input::Int("ID КС откуда труба выходит", 1, std::numeric_limits<int>::max());
    const int CStationIn_id = Input::Int("ID КС куда труба входит", 1, std::numeric_limits<int>::max());

    if (network.connect(targetPipe_id, CStationOut_id, CStationIn_id)) {
        const std::string message = "Труба с ID= " + std::to_string(targetPipe_id) + " была успешно подсоединена к КС с ID= "
                                                  + std::to_string(CStationOut_id) + " и "
                                                  + std::to_string(CStationIn_id) + '\n';
        Output::Success(message);
        return;
    }

    Output::Error("Ошибка во время присоединения, скорее всего неправильно введены ID КС\n");
}


void Console::handleDisconnectPipe() {
    const int pipe_id = Input::Int("ID трубы, которую следует отсоединить", 1, std::numeric_limits<int>::max());
    if (network.disconnect(pipe_id)) {
        Output::Success("Труба с ID= " + std::to_string(pipe_id) + " была успешно отсоединена, а так же все связанные с ней КС\n");
        return;
    }
        
    Output::Error("Ошибка во время присоединения, скорее всего не нашлось таких КС\n");

}

void Console::handleTopologicalSort() {
    std::vector<int> result;

    // Сортировка КС, при наличии цикла выводим ошибку
    if (!network.topologicalSort(result)) {
        Output::Error("В графе присутствует цикл - сортировка невозможна.\n");
        return;
    }

    // Вывод КС в полученном порядке
    Output::Message("Топологически отсортированный массив:\n");
    for (const auto& id : result) {
        Output::Message(std::format("{}->", id));
    }

    std::cout << '\n';
}


void Console::handleFindShortestPath() {
    const int start_id = Input::Int("ID начальной КС", 1, std::numeric_limits<int>::max());
    const int end_id = Input::Int("ID конечной КС", 1, std::numeric_limits<int>::max());

    long long length = 0;
    std::vector<int> path;

    if (!network.findShortestPath(start_id, end_id, length, path)) {
        Output::Error("Путь не найден.\n");
        return;
    }

    Output::Success("Кратчайший путь найден.\n");

    std::cout << "Маршрут: " << path.front();
    for (std::size_t i = 1; i < path.size(); i++) std::cout << " -> " << path[i];

    std::cout << "\nПротяженность: " << length << " км\n";
}

void Console::handleFindMaxFlow() {
    const int source_id = Input::Int("ID истока (начальной КС)", 1, std::numeric_limits<int>::max());
    const int sink_id = Input::Int("ID стока (конечной КС)", 1, std::numeric_limits<int>::max());

    if (source_id == sink_id) {
        Output::Error("Исток и сток не могут совпадать.\n");
        return;
    }

    long long max_flow = 0;

    if (!network.findMaxFlow(source_id, sink_id, max_flow)) {
        Output::Error("Не удалось рассчитать поток.\n");
        return;
    }

    Output::Success("Максимальный поток рассчитан.\n");
    std::cout << "Исток: " << source_id << "\nСток: " << sink_id << "\nМаксимальный поток: " << max_flow << " м³/ч\n";
}

void Console::run() {
    bool running = true;

    while (running) {
        Output::clearConsole();
        printMenu();

        // Чтение команды и запуск выбранного действия
        try {
            Output::Message("\nExit - в любом действии, чтобы вернуться в меню.\n");
            int action = Input::Int("Выбор", 0, static_cast<int>(mainMenuItems.size()));
            Output::clearConsole();

            switch (action) {
                case 1:
                    handleCreatePipe();
                    break;

                case 2:
                    handleCreateCStation();
                    break;

                case 3:
                    handlePrintNetwork();
                    continue;

                case 4:
                    handleEditPipe();
                    break;

                case 5:
                    handleEditCStation();
                    break;

                case 6:
                    handleDeletePipe();
                    break;

                case 7:
                    handleDeleteCStation();
                    break;

                case 8:
                    handleSave();
                    break;

                case 9:
                    handleLoad();
                    break;

                case 10:
                    handleConnectPipe();
                    break;
                case 11:
                    handleDisconnectPipe();
                    break;
                case 12:
                    handleTopologicalSort();
                    break;

                case 13:
                    handleFindShortestPath();
                    break;

                case 14:
                    handleFindMaxFlow();
                    break;

                case 0:
                    running = false;
                    break;

                default:
                    Output::Error("Нет такого пункта меню.\n");
                    break;
            }

            if (running) {
                Input::Pause();
            }
        } catch (Input::Command) {
            // Команда exit возвращает в меню, закрытый поток завершает программу
            if (!std::cin) {
                running = false;
            }
        }
    }
}
