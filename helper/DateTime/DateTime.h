#ifndef DATETIME_H
#define DATETIME_H

#include <chrono>
#include <ctime>
#include <string>

using namespace std;

class DateTime {
private:
    chrono::system_clock::time_point point;

public:
    DateTime();
    explicit DateTime(chrono::system_clock::time_point t);
    explicit DateTime(time_t t);

    static DateTime now();

    chrono::system_clock::time_point getTimePoint() const;
    void setTimePoint(chrono::system_clock::time_point t);

    time_t getTimeT() const;
    void setTimeT(time_t t);

    tm getLocalTm() const;

    void addDays(int days);
    void addHours(int hours);
    void addMinutes(int minutes);

    bool operator<=(const DateTime& other) const;

    string toString() const;
};

#endif
