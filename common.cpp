#include "common.h"

std::vector<std::string> split(const std::string& s, char delim) {

	std::vector<std::string> result;
	std::stringstream ss(s);
	std::string item;

	while (getline(ss, item, delim)) {
		result.push_back(item);
	}

	return result;
}


bool topic_matches(const std::string& pattern, const std::string& topic) {

    if (pattern == topic) {
        return true;
    }

    auto plus_pos = pattern.find('+');
    auto star_pos = pattern.find('*');
    
    if (plus_pos == std::string::npos && star_pos == std::string::npos) {
        return false; 
    }

    auto pattern_parts = split(pattern, '/');
    auto topic_parts = split(topic, '/');

    size_t p = 0, t = 0;
    size_t pattern_len = pattern_parts.size();
    size_t topic_len = topic_parts.size();

    while (p < pattern_len && t < topic_len) {
        if (pattern_parts[p] == "+") {

            p++;
            t++;
        } else if (pattern_parts[p] == "*") {
            
            if (p + 1 == pattern_len) {
                
                return true;
            }
           
            p++; 
            while (t < topic_len && topic_parts[t] != pattern_parts[p]) {
                t++;
            }
            if (t == topic_len) {

                return false;
            }
        } else {
           
            if (pattern_parts[p] != topic_parts[t]) {
                return false;
            }
            p++;
            t++;
        }
    }

   while (p < pattern_len && pattern_parts[p] == "*") {
        p++;
    }

    return p == pattern_len && t == topic_len;
}

