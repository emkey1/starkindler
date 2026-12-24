// The Mac app's updater, see update.cpp. The game talks to it through platform.h.
#pragma once
#include <string>
struct UpdateSource { // the app uses this as it stands; tests/update_test.cpp points it at stand-ins
    std::string tools;                                                                      // goes in front of the path of every program it runs
    std::string api = "https://api.github.com/repos/emkey1/starkindler/releases/latest";
    std::string files = "https://github.com/emkey1/starkindler/releases/download/";         // nothing from anywhere else gets opened
    std::string rule = "identifier \"io.github.emkey1.Starkindler\" and anchor apple generic and certificate 1[field.1.2.840.113635.100.6.2.6] and certificate leaf[field.1.2.840.113635.100.6.1.13] and certificate leaf[subject.OU] = \"UYU5FM4LQ4\""; // signed with the maker's Developer ID
    bool gatekeeper = true;                                                                 // and notarized by Apple
    std::string app;                                                                        // the app to replace; empty: the one that is running
    std::string version;                                                                    // the version it is; empty: this one
    double wait = 5;                                                                        // seconds after the start before the daily look
};
void updateStart(const UpdateSource& from = {});
bool updateDone(); // the new version is in place and opens once this one has quit
void updateStop(); // quitting: leave nothing half done behind
