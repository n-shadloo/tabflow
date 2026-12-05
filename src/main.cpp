#include <iostream>
#include <string>

#include "session.h"

using namespace std;


int main()
{
    Session session;
    string line;
    while (!session.ended && getline(cin, line))
    {
        string output;
        execute_command(session, line, output);
        cout << output;
    }

    free_session(session);
    return 0;
}
