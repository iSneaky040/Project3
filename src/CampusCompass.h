#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>

#include "Graph.h"

struct Student {
    std::string name;
    std::string studentId;  // kept as text so leading zeros survive
    int residenceID;
    std::set<std::string> classes;  
};

struct ClassInfo {
    int locationID;
    int startTime;  
    int endTime;
};

class CampusCompass {
private:
    std::string Buffer;

    bool ReportResult(bool wasSuccessful);
    bool ReportText(const std::string& text);
    bool HandleInsert(const std::string& line);
    bool HandleEdgeClosure(const std::vector<std::string>& args);
    bool HandleTwoPointPath(const std::string& command, const std::vector<std::string>& args);

    Graph campusGraph;
    std::map<std::string, ClassInfo> classMap;
    std::map<std::string, Student> students;

    static std::vector<std::string> splitCsvLine(const std::string& line);
    static int parseTime(const std::string& timeStr);

public:
    CampusCompass();

    bool ParseCSV(const std::string& edges_filepath, const std::string& classes_filepath);
    bool ParseCommand(const std::string& command);

    std::string takeOutput();                      // returns the output buffer and clears it
    std::string RunInput(const std::string& input);  // runs a whole input, returns all output

    // loads the data
    bool loadEdges(const std::string& filepath);
    bool loadClasses(const std::string& filepath);

    // validation functions 
    static bool validateStudentId(const std::string& studentId);
    static bool validateName(const std::string& name);
    static bool validateClassId(const std::string& classId);
    static bool parseNonNegativeInt(const std::string& text, int& value);

    // student functions
    bool insertStudent(const std::string& name, const std::string& studentId, int residenceID, const std::vector<std::string>& classCodes);
    bool removeStudent(const std::string& studentId);
    bool dropClass(const std::string& studentId, const std::string& classCode);
    bool replaceClass(const std::string& studentId, const std::string& oldClassCode, const std::string& newClassCode);
    // Returns how many students lost the class
    int removeClassFromAllStudents(const std::string& classCode);

    // graph functions
    void toggleEdge(int First_location, int Second_location);
    std::string edgeStatus(int First_location, int Second_location) const;
    bool isConnected(int First_location, int Second_location) const;

    // reports 
    std::string shortestEdgesReport(const std::string& studentId) const;
    std::string studentZoneReport(const std::string& studentId) const;
    std::string scheduleReport(const std::string& studentId) const;
};