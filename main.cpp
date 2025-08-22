#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <cmath>    // For llround
#include "json.hpp" // nlohmann/json

using json = nlohmann::json;
using namespace std;

// This function is correct from the previous fix
long long decodeValue(const string &value, int base)
{
    long long result = 0;
    for (char c : value)
    {
        int digit;
        if (c >= '0' && c <= '9')
        {
            digit = c - '0';
        }
        else if (c >= 'a' && c <= 'f')
        {
            digit = c - 'a' + 10;
        }
        else if (c >= 'A' && c <= 'F')
        {
            digit = c - 'A' + 10;
        }
        else
        {
            continue;
        }
        result = result * base + digit;
    }
    return result;
}

int main()
{
    ifstream file("testcase.json");
    if (!file.is_open())
    {
        cerr << "Error: Could not open JSON file\n";
        return 1;
    }

    json j;
    file >> j;

    int k = j["keys"]["k"];

    vector<long long> xs; // Use long long for xs for consistency
    vector<long double> ys;

    int points_read = 0;
    for (auto it = j.begin(); it != j.end(); ++it)
    {
        if (it.key() == "keys")
            continue;
        if (points_read >= k)
            break;

        long long x = stoll(it.key());
        int base = stoi(it.value()["base"].get<string>());
        string val = it.value()["value"].get<string>();
        long long y = decodeValue(val, base);

        xs.push_back(x);
        ys.push_back(static_cast<long double>(y));
        points_read++;
    }

    if (xs.size() < k)
    {
        cerr << "Error: Not enough points in JSON to reconstruct the secret.\n";
        return 1;
    }

    // FIXED: Numerically stable Lagrange interpolation
    long double secret = 0.0;
    for (size_t i = 0; i < xs.size(); i++)
    {
        // Use integer types for numerator and denominator to preserve precision
        long long numerator = 1;
        long long denominator = 1;

        for (size_t j = 0; j < xs.size(); j++)
        {
            if (i != j)
            {
                // L_i(0) = product of (-x_j) / (x_i - x_j)
                numerator *= -xs[j];
                denominator *= (xs[i] - xs[j]);
            }
        }

        // Perform division with high-precision types only at the end.
        // This minimizes precision loss.
        secret += ys[i] * (static_cast<long double>(numerator) / denominator);
    }

    cout << "Secret c = " << llround(secret) << endl;

    return 0;
}