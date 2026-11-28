#include <catch2/catch_test_macros.hpp>
#include <string>

#include "CampusCompass.h"

using namespace std;

static CampusCompass makeCompass() {
    CampusCompass compass;
    compass.ParseCSV("data/edges.csv", "data/classes.csv");
    return compass;
}

// Required test 1: at least five incorrect commands.
TEST_CASE("Incorrect commands are rejected", "[invalid]") {
    string input = R"(8
insert "A1" 44467874 1 1 COP3530
insert "Angel" 4446874 1 1 COP3530
insert "Angel" 44467874 1 1 cop3530
insert "Angel" 44467874 1 2 COP3530
insert "Angel" 44467874 1 7 COP3530 COP3502 COP3503 COP3504 COT3100 CDA3101 MAC2311
insrt "Angel" 44467874 1 1 COP3530
dropClass 44467874
isConnected 1
)";
    string expectedOutput = R"(unsuccessful
unsuccessful
unsuccessful
unsuccessful
unsuccessful
unsuccessful
unsuccessful
unsuccessful
)";
    CampusCompass compass = makeCompass();
    REQUIRE(compass.RunInput(input) == expectedOutput);
}

// Required test 2: at least three edge cases.
TEST_CASE("Edge cases", "[edge]") {
    CampusCompass compass = makeCompass();

    SECTION("removing a student that does not exist") {
        REQUIRE(compass.RunInput("1\nremove 11111111\n") == "unsuccessful\n");
    }

    SECTION("UFIDs must be unique") {
        string input = R"(2
insert "Mat" 22222222 1 1 COP3530
insert "Mat Two" 22222222 2 1 MAC2311
)";
        REQUIRE(compass.RunInput(input) == "successful\nunsuccessful\n");
    }

    SECTION("dropping a student's only class removes the student") {
        string input = R"(3
insert "Angel" 22222222 1 1 COP3530
dropClass 22222222 COP3530
remove 22222222
)";
        REQUIRE(compass.RunInput(input) == "successful\nsuccessful\nunsuccessful\n");
    }

    SECTION("removeClass for a class nobody has") {
        REQUIRE(compass.RunInput("1\nremoveClass COP3530\n") == "unsuccessful\n");
    }

    SECTION("checkEdgeStatus covers open, closed and DNE") {
        string input = R"(4
checkEdgeStatus 1 2
toggleEdgesClosure 1 1 2
checkEdgeStatus 2 1
checkEdgeStatus 1 56
)";
        REQUIRE(compass.RunInput(input) == "open\nsuccessful\nclosed\nDNE\n");
    }
}

// Required test 3: dropClass, removeClass, remove and replaceClass.
TEST_CASE("dropClass, removeClass, remove and replaceClass", "[commands]") {
    CampusCompass compass = makeCompass();
    string input = R"(12
insert "Angel" 10000001 1 1 COP3502
insert "Alex" 10000002 1 2 COP3502 MAC2311
insert "Marcos" 10000003 1 2 COP3502 MAC2311
dropClass 10000002 MAC2311
dropClass 10000002 MAC2311
replaceClass 10000003 MAC2311 PHY2048
replaceClass 10000003 COP3502 PHY2048
replaceClass 10000003 COP3502 COP3503
remove 10000001
remove 10000001
removeClass COP3502
removeClass COP3503
)";
    string expectedOutput = R"(successful
successful
successful
successful
unsuccessful
successful
unsuccessful
successful
successful
unsuccessful
1
1
)";
    REQUIRE(compass.RunInput(input) == expectedOutput);
}

// Required test 4: a class is reachable, then edges close and it is not.
TEST_CASE("printShortestEdges after closing edges", "[shortest]") {
    CampusCompass compass = makeCompass();

    string setup = R"(2
insert "Angel" 44467874 1 3 COP3530 MAC2311 PHY2048
printShortestEdges 44467874
)";
    string expectedBefore = R"(successful
Time For Shortest Edges: Angel
COP3530: 23
MAC2311: 18
PHY2048: 20
)";
    REQUIRE(compass.RunInput(setup) == expectedBefore);

    string closeEdge = R"(2
toggleEdgesClosure 1 49 56
printShortestEdges 44467874
)";
    string expectedAfter = R"(successful
Time For Shortest Edges: Angel
COP3530: 23
MAC2311: 18
PHY2048: -1
)";
    REQUIRE(compass.RunInput(closeEdge) == expectedAfter);

    // Re-opening the edge makes the class reachable again.
    string reopenEdge = R"(2
toggleEdgesClosure 1 49 56
printShortestEdges 44467874
)";
    string expectedReopened = R"(successful
Time For Shortest Edges: Angel
COP3530: 23
MAC2311: 18
PHY2048: 20
)";
    REQUIRE(compass.RunInput(reopenEdge) == expectedReopened);
}

// Required test 5: printStudentZone and isConnected on the same scenario.
TEST_CASE("printStudentZone and isConnected", "[zone]") {
    CampusCompass compass = makeCompass();
    string input = R"(5
insert "Angel" 44467874 1 3 COP3530 MAC2311 PHY2048
printStudentZone 44467874
isConnected 1 56
toggleEdgesClosure 1 49 56
isConnected 1 56
)";
    string expectedOutput = R"(successful
Student Zone Cost For Angel: 43
successful
successful
unsuccessful
)";
    REQUIRE(compass.RunInput(input) == expectedOutput);
}