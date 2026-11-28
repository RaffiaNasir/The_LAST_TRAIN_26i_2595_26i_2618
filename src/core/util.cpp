#include "util.h"
#include<iostream>
using namespace std;
int clampInt(int val,int minVal,int maxVal){
    if (val<minVal){
        return minVal;
    }
    if(val>maxVal){
        return maxVal;
    }
    return val;
}
void trimWhitespace(char* str){
    int i=0;
    while(str[i]!='\0'){
        i++;
        
    }
    i--;
    while(i>=0&&(str[i]==' '|| str[i]=='\t'||str[i]=='\r'||str[i]=='\n')) {
        str[i]='\0';
        i--;
    }
    }



bool stringEquals( const char* a,const char* b){
    int i=0;
    while(a[i]!='\0'&& a[i]==b[i]) {
        i++;
    }
    return a[i]==b[i];
}
void printHeader( const char* title){
    cout<<"===================================\n";
    cout<<" "<< title <<"\n";
    cout<<"===================================\n";


}
void clearScreen(){
 cout<<"\033[2J\033[H";

}