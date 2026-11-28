#include "CampusCompass.h"

#include <fstream>
#include <sstream>
#include <utility>

// ---------- small helper functions ----------

static bool isDigit(char letter) {
    return letter >= '0' && letter <= '9';
}

// removes spaces, tabs and \r from both ends of a string
static std::string trim(const std::string& text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// splits a line into words 
static std::vector<std::string> splitWords(const std::string& text) {
    std::vector<std::string> words;
    std::stringstream stream(text);
    std::string word;
    while (stream >> word) {
        words.push_back(word);
    }
    return words;
}

CampusCompass::CampusCompass() {
}

// loading the csv files 

std::vector<std::string> CampusCompass::splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        fields.push_back(trim(field));
    }
    return fields;
}

// turns "HH:MM" into minutes after midnight.
int CampusCompass::parseTime(const std::string& timeStr) {
    size_t colon = timeStr.find(':');
    if (colon == std::string::npos) {
        return 0;
    }
    int hours = 0;
    int minutes = 0;
    if (!parseNonNegativeInt(timeStr.substr(0, colon), hours) ||
        !parseNonNegativeInt(timeStr.substr(colon + 1), minutes)) {
        return 0;
    }
    if (hours < 7) {
        hours = hours + 12;
    }
    return hours * 60 + minutes;
}

bool CampusCompass::loadEdges(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        std::vector<std::string> fields = splitCsvLine(line);
        if (fields.size() < 5) {
            continue;
        }
        int firstLocation = 0;
        int secondLocation = 0;
        int travelTime = 0;
        if (!parseNonNegativeInt(fields[0], firstLocation) ||
            !parseNonNegativeInt(fields[1], secondLocation) ||
            !parseNonNegativeInt(fields[4], travelTime)) {
            continue;
        }
        campusGraph.addEdge(firstLocation, secondLocation, travelTime);
    }
    return true;
}

bool CampusCompass::loadClasses(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        std::vector<std::string> fields = splitCsvLine(line);
        if (fields.size() < 4) {
            continue;
        }
        int locationID = 0;
        if (!validateClassId(fields[0]) || !parseNonNegativeInt(fields[1], locationID)) {
            continue;
        }
        ClassInfo info;
        info.locationID = locationID;
        info.startTime = parseTime(fields[2]);
        info.endTime = parseTime(fields[3]);
        classMap[fields[0]] = info;
    }
    return true;
}

bool CampusCompass::ParseCSV(const std::string& edges_filepath,
                             const std::string& classes_filepath) {
    bool edgesLoaded = loadEdges(edges_filepath);
    if (!edgesLoaded) {
        edgesLoaded = loadEdges("../" + edges_filepath);
    }
    bool classesLoaded = loadClasses(classes_filepath);
    if (!classesLoaded) {
        classesLoaded = loadClasses("../" + classes_filepath);
    }
    return edgesLoaded && classesLoaded;
}

// checking input 

// ufid: exactly 8 digits
bool CampusCompass::validateStudentId(const std::string& studentId) {
    if (studentId.size() != 8) {
        return false;
    }
    for (size_t i = 0; i < studentId.size(); i++) {
        if (!isDigit(studentId[i])) {
            return false;
        }
    }
    return true;
}

// name: only letters and spaces
bool CampusCompass::validateName(const std::string& name) {
    if (name.empty()) {
        return false;
    }
    for (size_t i = 0; i < name.size(); i++) {
        char letter = name[i];
        bool isLower = (letter >= 'a' && letter <= 'z');
        bool isUpper = (letter >= 'A' && letter <= 'Z');
        if (!isLower && !isUpper && letter != ' ') {
            return false;
        }
    }
    return true;
}

// class code: 3 capital letters then 4 digits
bool CampusCompass::validateClassId(const std::string& classId) {
    if (classId.size() != 7) {
        return false;
    }
    for (size_t i = 0; i < 3; i++) {
        if (classId[i] < 'A' || classId[i] > 'Z') {
            return false;
        }
    }
    for (size_t i = 3; i < 7; i++) {
        if (!isDigit(classId[i])) {
            return false;
        }
    }
    return true;
}

// converts text to an int, only digits allowed 
bool CampusCompass::parseNonNegativeInt(const std::string& text, int& value) {
    if (text.empty() || text.size() > 9) {
        return false;
    }
    int result = 0;
    for (size_t i = 0; i < text.size(); i++) {
        if (!isDigit(text[i])) {
            return false;
        }
        result = result * 10 + (text[i] - '0');
    }
    value = result;
    return true;
}

// student functions 

bool CampusCompass::insertStudent(const std::string& name, const std::string& studentId, int residenceID, const std::vector<std::string>& classCodes) {
    if (!validateName(name) || !validateStudentId(studentId)) {
        return false;
    }
    if (classCodes.size() < 1 || classCodes.size() > 6) {
        return false;
    }
    if (students.count(studentId) > 0) {
        return false;  // id already used
    }

    Student newStudent;
    newStudent.name = name;
    newStudent.studentId = studentId;
    newStudent.residenceID = residenceID;
    for (size_t i = 0; i < classCodes.size(); i++) {
        if (!validateClassId(classCodes[i])) {
            return false;
        }
        newStudent.classes.insert(classCodes[i]);
    }
    if (newStudent.classes.size() != classCodes.size()) {
        return false;
    }
    students[studentId] = newStudent;
    return true;
}

bool CampusCompass::removeStudent(const std::string& studentId) {
    return students.erase(studentId) > 0;
}

bool CampusCompass::dropClass(const std::string& studentId, const std::string& classCode) {
    if (students.count(studentId) == 0) {
        return false;
    }
    Student& student = students[studentId];
    if (student.classes.count(classCode) == 0) {
        return false;
    }
    student.classes.erase(classCode);
    if (student.classes.empty()) {
        students.erase(studentId);
    }
    return true;
}

bool CampusCompass::replaceClass(const std::string& studentId, const std::string& oldClassCode,
                                 const std::string& newClassCode) {
    if (students.count(studentId) == 0) {
        return false;
    }
    // the new class has to be a real class from classes.csv
    if (!validateClassId(newClassCode) || classMap.count(newClassCode) == 0) {
        return false;
    }
    Student& student = students[studentId];
    if (student.classes.count(oldClassCode) == 0) {
        return false;
    }
    if (student.classes.count(newClassCode) > 0) {
        return false;
    }
    student.classes.erase(oldClassCode);
    student.classes.insert(newClassCode);
    return true;
}

int CampusCompass::removeClassFromAllStudents(const std::string& classCode) {
    if (!validateClassId(classCode)) {
        return 0;
    }
    int studentsAffected = 0;
    std::vector<std::string> studentsWithNoClasses;

    for (auto& entry : students) {
        Student& student = entry.second;
        if (student.classes.count(classCode) > 0) {
            student.classes.erase(classCode);
            studentsAffected++;
            if (student.classes.empty()) {
                studentsWithNoClasses.push_back(entry.first);
            }
        }
    }
    for (size_t i = 0; i < studentsWithNoClasses.size(); i++) {
        students.erase(studentsWithNoClasses[i]);
    }
    return studentsAffected;
}

//  graph functions 

void CampusCompass::toggleEdge(int First_location, int Second_location) {
    campusGraph.toggleEdge(First_location, Second_location);
}

std::string CampusCompass::edgeStatus(int First_location, int Second_location) const {
    return campusGraph.getEdgeInfo(First_location, Second_location);
}

bool CampusCompass::isConnected(int First_location, int Second_location) const {
    return campusGraph.isConnected(First_location, Second_location);
}

// reports 

std::string CampusCompass::shortestEdgesReport(const std::string& studentId) const {
    if (students.count(studentId) == 0) {
        return "";
    }
    const Student& student = students.at(studentId);
    std::map<int, int> travelTimes = campusGraph.shortestTime(student.residenceID);

    std::string report = "Time For Shortest Edges: " + student.name + "\n";
    for (const std::string& classCode : student.classes) {
        int travelTime = -1;  // stays -1 if the class can't be reached
        if (classMap.count(classCode) > 0) {
            int classLocation = classMap.at(classCode).locationID;
            if (travelTimes.count(classLocation) > 0) {
                travelTime = travelTimes.at(classLocation);
            }
        }
        report = report + classCode + ": " + std::to_string(travelTime) + "\n";
    }
    return report;
}

std::string CampusCompass::studentZoneReport(const std::string& studentId) const {
    if (students.count(studentId) == 0) {
        return "";
    }
    const Student& student = students.at(studentId);

    std::vector<int> classLocations;
    for (const std::string& classCode : student.classes) {
        if (classMap.count(classCode) > 0) {
            classLocations.push_back(classMap.at(classCode).locationID);
        }
    }
    int cost = campusGraph.studentZoneCost(student.residenceID, classLocations);
    return "Student Zone Cost For " + student.name + ": " + std::to_string(cost) + "\n";
}

// extra credit
std::string CampusCompass::scheduleReport(const std::string& studentId) const {
    if (students.count(studentId) == 0) {
        return "";
    }
    const Student& student = students.at(studentId);

    // only use classes that are in classes.csv
    std::vector<std::string> codes;
    for (const std::string& classCode : student.classes) {
        if (classMap.count(classCode) > 0) {
            codes.push_back(classCode);
        }
    }
    if (codes.size() < 2) {
        return "unsuccessful\n";
    }

    // bubble sort by start time. it never swaps equal start times, so ties
    // stay in alphabetical order
    for (size_t pass = 0; pass < codes.size(); pass++) {
        for (size_t i = 0; i + 1 < codes.size() - pass; i++) {
            if (classMap.at(codes[i]).startTime > classMap.at(codes[i + 1]).startTime) {
                std::swap(codes[i], codes[i + 1]);
            }
        }
    }

    std::string report = "Schedule Check for " + student.name + ":\n";
    for (size_t i = 0; i + 1 < codes.size(); i++) {
        const ClassInfo& current = classMap.at(codes[i]);
        const ClassInfo& next = classMap.at(codes[i + 1]);
        int timeGap = next.startTime - current.endTime;
        std::map<int, int> travelTimes = campusGraph.shortestTime(current.locationID);

        bool canMakeIt = false;
        if (travelTimes.count(next.locationID) > 0) {
            if (timeGap >= travelTimes.at(next.locationID)) {
                canMakeIt = true;
            }
        }
        report = report + codes[i] + " - " + codes[i + 1] + ": ";
        if (canMakeIt) {
            report = report + "successful\n";
        } else {
            report = report + "unsuccessful\n";
        }
    }
    return report;
}

// commands 

std::string CampusCompass::takeOutput() {
    std::string text = Buffer;
    Buffer = "";
    return text;
}

// adds successful/unsuccessful to the output
bool CampusCompass::ReportResult(bool wasSuccessful) {
    if (wasSuccessful) {
        Buffer = Buffer + "successful\n";
    } else {
        Buffer = Buffer + "unsuccessful\n";
    }
    return wasSuccessful;
}

// adds a report to the output.
bool CampusCompass::ReportText(const std::string& text) {
    if (text.empty()) {
        return ReportResult(false);
    }
    Buffer = Buffer + text;
    return true;
}

bool CampusCompass::HandleInsert(const std::string& line) {
    // the name is the part between the two quotes
    size_t firstQuote = line.find('"');
    if (firstQuote == std::string::npos) {
        return ReportResult(false);
    }
    size_t secondQuote = line.find('"', firstQuote + 1);
    if (secondQuote == std::string::npos) {
        return ReportResult(false);
    }
    if (trim(line.substr(0, firstQuote)) != "insert") {
        return ReportResult(false);
    }
    std::string name = line.substr(firstQuote + 1, secondQuote - firstQuote - 1);

    // everything after the name is id, residence, N, then the class codes
    std::vector<std::string> words = splitWords(line.substr(secondQuote + 1));
    if (words.size() < 3) {
        return ReportResult(false);
    }
    int residenceID = 0;
    int classCount = 0;
    if (!parseNonNegativeInt(words[1], residenceID) ||
        !parseNonNegativeInt(words[2], classCount)) {
        return ReportResult(false);
    }
    // there must be exactly N class codes
    if (classCount < 1 || classCount > 6) {
        return ReportResult(false);
    }
    if (words.size() != static_cast<size_t>(3 + classCount)) {
        return ReportResult(false);
    }

    std::vector<std::string> classCodes;
    for (int i = 0; i < classCount; i++) {
        classCodes.push_back(words[3 + i]);
    }
    return ReportResult(insertStudent(name, words[0], residenceID, classCodes));
}

bool CampusCompass::HandleEdgeClosure(const std::vector<std::string>& args) {
    int edgeCount = 0;
    if (args.empty() || !parseNonNegativeInt(args[0], edgeCount)) {
        return ReportResult(false);
    }
    if (args.size() != static_cast<size_t>(1 + 2 * edgeCount)) {
        return ReportResult(false);
    }
    // turn all the numbers into ints first, in case one is bad
    std::vector<int> locations;
    for (size_t i = 1; i < args.size(); i++) {
        int location = 0;
        if (!parseNonNegativeInt(args[i], location)) {
            return ReportResult(false);
        }
        locations.push_back(location);
    }
    // locations go in pairs
    for (size_t i = 0; i + 1 < locations.size(); i = i + 2) {
        toggleEdge(locations[i], locations[i + 1]);
    }
    return ReportResult(true);
}

bool CampusCompass::HandleTwoPointPath(const std::string& command,
                                       const std::vector<std::string>& args) {
    int firstLocation = 0;
    int secondLocation = 0;
    if (args.size() != 2 || !parseNonNegativeInt(args[0], firstLocation) ||
        !parseNonNegativeInt(args[1], secondLocation)) {
        return ReportResult(false);
    }
    if (command == "checkEdgeStatus") {
        Buffer = Buffer + edgeStatus(firstLocation, secondLocation) + "\n";
        return true;
    }
    return ReportResult(isConnected(firstLocation, secondLocation));
}

bool CampusCompass::ParseCommand(const std::string& command) {
    std::string line = trim(command);
    if (line.empty()) {
        return ReportResult(false);
    }

    // first word is the command name, the rest are the arguments
    std::stringstream lineStream(line);
    std::string commandName;
    lineStream >> commandName;

    if (commandName == "insert") {
        return HandleInsert(line);
    }

    std::string restOfLine;
    std::getline(lineStream, restOfLine);
    std::vector<std::string> args = splitWords(restOfLine);

    if (commandName == "remove" && args.size() == 1) {
        return ReportResult(removeStudent(args[0]));
    }
    if (commandName == "dropClass" && args.size() == 2) {
        return ReportResult(dropClass(args[0], args[1]));
    }
    if (commandName == "replaceClass" && args.size() == 3) {
        return ReportResult(replaceClass(args[0], args[1], args[2]));
    }
    if (commandName == "removeClass" && args.size() == 1) {
        int studentsAffected = removeClassFromAllStudents(args[0]);
        if (studentsAffected == 0) {
            return ReportResult(false);
        }
        Buffer = Buffer + std::to_string(studentsAffected) + "\n";
        return true;
    }
    if (commandName == "toggleEdgesClosure") {
        return HandleEdgeClosure(args);
    }
    if (commandName == "checkEdgeStatus" || commandName == "isConnected") {
        return HandleTwoPointPath(commandName, args);
    }
    if (commandName == "printShortestEdges" && args.size() == 1) {
        return ReportText(shortestEdgesReport(args[0]));
    }
    if (commandName == "printStudentZone" && args.size() == 1) {
        return ReportText(studentZoneReport(args[0]));
    }
    if (commandName == "verifySchedule" && args.size() == 1) {
        return ReportText(scheduleReport(args[0]));
    }

    // unknown or misspelled command
    return ReportResult(false);
}

// runs a whole input 
std::string CampusCompass::RunInput(const std::string& input) {
    std::stringstream inputStream(input);
    std::string countLine;
    int commandCount = 0;
    if (!std::getline(inputStream, countLine) ||
        !parseNonNegativeInt(trim(countLine), commandCount)) {
        return "";
    }
    for (int i = 0; i < commandCount; i++) {
        std::string line;
        if (!std::getline(inputStream, line)) {
            break;
        }
        ParseCommand(line);
    }
    return takeOutput();
}