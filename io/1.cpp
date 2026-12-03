#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <iomanip>


struct Table
{
    std::vector<std::string> headers;
    std::vector<std::vector<double>> data;
};


Table parse_file(const std::string& filename)
{
    std::ifstream file(filename);

    if (!file.is_open())
        throw std::runtime_error("Cannot open file: " + filename);

    Table table;
    std::string line;

    if (!std::getline(file, line))
        throw std::runtime_error("File is empty");

    char delimiter = 
		(line.find('\t') != std::string::npos) ? '\t' : ',';


	std::stringstream ss0(line);
	std::string header;

	while (std::getline(ss0, header, delimiter))
	{
		if (header.empty())
			throw std::runtime_error("Empty column name");

		table.headers.push_back(header);
	}

    if (table.headers.empty())
        throw std::runtime_error("No column names");


    std::size_t line_number = 1;

    while (std::getline(file, line))
    {
        ++line_number;

        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string token;
        std::vector<double> row;

        while (std::getline(ss, token, delimiter))
        {
            std::stringstream value_stream(token);
            double value;
            char extra;

            if (!(value_stream >> value) ||
                (value_stream >> extra))
            {
                throw std::runtime_error(
                    "Invalid number at line " +
                    std::to_string(line_number) +
                    ", column " +
                    std::to_string(row.size() + 1) +
                    ": \"" + token + "\""
                );
            }

            row.push_back(value);
        }

        if (row.size() != table.headers.size())
        {
            throw std::runtime_error(
                "Wrong number of values at line " +
                std::to_string(line_number) +
                ": expected " +
                std::to_string(table.headers.size()) +
                ", got " +
                std::to_string(row.size())
            );
        }

        table.data.push_back(std::move(row));
    }

    return table;
}


void print_table(const Table& table)
{
    for (std::size_t i = 0; i < table.headers.size(); ++i)
    {
        if (i != 0)
            std::cout << '\t';

        std::cout << table.headers[i];
    }

    std::cout << '\n';

    for (const auto& row : table.data)
    {
        for (std::size_t i = 0; i < row.size(); ++i)
        {
            if (i != 0)
                std::cout << '\t';

            std::cout << row[i];
        }

        std::cout << '\n';
    }
}


int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Usage: " << argv[0] << " <filename>\n";
        return 1;
    }

    try
    {
        Table table = parse_file(argv[1]);
        print_table(table);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Some error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}

