#include <iostream>
#include <limits>
#include <string>

#include "CampusCompass.h"

int main() {
    CampusCompass compass;

    // load the csv files
    compass.ParseCSV("data/edges.csv", "data/classes.csv");

    int numberOfCommands = 0;
    std::cin >> numberOfCommands;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::string command;
    for (int i = 0; i < numberOfCommands; i++) {
        std::getline(std::cin, command);
        compass.ParseCommand(command);
        std::cout << compass.takeOutput();
    }
    return 0;
}