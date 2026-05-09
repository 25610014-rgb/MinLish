#include "DateTime/DateTime.h"

using namespace std;

static tm localTimeFromTimeT(time_t t) {
    tm tm_buf{};
#ifdef _WIN32
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif
    return tm_buf;
}

DateTime::DateTime() {
    time_t t = time(nullptr);
    point = chrono::system_clock::from_time_t(t);
}

DateTime::DateTime(chrono::system_clock::time_point t) : point(t) {}

DateTime::DateTime(time_t t) : point(chrono::system_clock::from_time_t(t)) {}

DateTime DateTime::now() {
    time_t t = time(nullptr);
    return DateTime(t);
}

chrono::system_clock::time_point DateTime::getTimePoint() const { return point; }

void DateTime::setTimePoint(chrono::system_clock::time_point t) { point = t; }

time_t DateTime::getTimeT() const {
    return chrono::system_clock::to_time_t(point);
}

void DateTime::setTimeT(time_t t) {
    point = chrono::system_clock::from_time_t(t);
}

tm DateTime::getLocalTm() const {
    return localTimeFromTimeT(getTimeT());
}

void DateTime::addDays(int days) {
    point += chrono::hours(24) * days;
}

void DateTime::addHours(int hours) {
    point += chrono::hours(hours);
}

void DateTime::addMinutes(int minutes) {
    point += chrono::minutes(minutes);
}

bool DateTime::operator<=(const DateTime& other) const {
    return point <= other.point;
}

string DateTime::toString() const {
    tm local = getLocalTm();
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &local);
    return string(buf);
}
