#include <iostream>
#include <cstring>
#include <cstdlib>
#include "util.h"
// utilities, clamping, and screen control
// Primitive helper
int clampInt(int val, int minVal, int maxVal){
if (val<minVal) {
return minVal;
}
else if (val> maxVal) {
return maxVal;
}
else { 
return val;
}
}

void trimWhitespace(char* str){
    int start = 0;
    while (str[start] == ' ' || str[start] == '\t' || str[start] == '\n' || str[start] == '\r'){
        start++;
        }
    int len = 0;
    while (str[start + len] != '\0') {
        str[len] = str[len + start];
        len++;
    }
    str[len] = '\0';
    while (len > 0 && (str[len-1] == ' ' || str[len-1] == '\n' || str[len-1] == '\t' || str[len-1] == '\r')) {
        len--;
        str[len] = '\0';
    }
}

bool stringEquals(const char* a, const char* b)
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return false;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}



void printHeader(const char* title){

    int len = strlen(title);


    std::cout << "\n";
    for (int i = 0; i < len; i++) {
        std::cout << '=';
    }
    std::cout << "\n";


    std::cout << title << "\n";

    for (int i = 0; i < len; i++) {
        std::cout << '=';
    }
    std::cout << "\n\n";

}

void clearScreen(){
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

