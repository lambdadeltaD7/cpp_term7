#include <iostream>
#include <algorithm>
#include <sstream>
#include <fstream>
#include <unordered_map>


typedef std::unordered_map<std::string, std::string> dict_t;


enum class Method
{
	nothing,
	add,
	find
};


Method char2method(char c)
{
	switch( c )
	{
		case 'a':
			return Method::add;
		case 'f':
			return Method::find;
		case 'n':
			return Method::nothing;
		default: 
			throw std::runtime_error("invalid MODE");
	}
}


std::string str_tolower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c){ return std::tolower(c); }
                  );
    return s;
}


std::string process_token
(
	const std::string& token,
	Method method,
	dict_t& new_dict	
)
{
	if ( new_dict.find(token) != new_dict.end() )
		return new_dict[token];

	switch( method )
	{
		case Method::nothing:
			return "";
		
		case Method::add:
			new_dict[token] = token + "_DYN";
			return new_dict[token];

		case Method::find:
			throw std::runtime_error("Method::find is not implemented");
		
		default:
			throw std::runtime_error("Unknown method in process_token");
	}
}


std::pair < std::string, dict_t >
process_text
(	
	const std::string& text,
	const dict_t& dict,
	Method method
)
{
	std::string res;
	dict_t new_dict = dict;
	
	std::stringstream ss_text(text);
	std::string line;
	std::string token;
	
	while ( getline(ss_text, line) )
	{
		std::stringstream ss_line(line);
		while ( getline(ss_line, token, ' ') )
		{
			std::string processed_token = process_token(
				str_tolower(token),
				method,
				new_dict	
			);
			res += ( processed_token + " " );
		}
		
		res += "\n";
	} 

	return std::pair{res, new_dict};
}


dict_t file2dict(const std::string& filename)
{
	std::ifstream f(filename);
	if ( !f.is_open() )
		throw std::runtime_error("Can't open DICT file: " + filename);

	dict_t dict;
	std::string line;
	std::string key;
	std::string val;
	
	while( getline(f, line) )
	{
		if (line.empty())
			continue;

		std::stringstream ss(line);
		getline(ss, key, ' ');

		if ( !getline(ss, val , ' ') )
			throw std::runtime_error("no value for key=" + key);

		dict[str_tolower(key)] = val;
	}
	
	return dict;
}


void print_help(char* argv[])
{
	std::cout << "Usage: " << argv[0] << " TEXT DICT [MODE]" << std::endl;	
	std::cout << "Translate the TEXT using DICT" << std::endl;
	std::cout << "MODE    what to do if token not in DICT" << std::endl;
	std::cout << "  nothing    drop the token" << std::endl; 
	std::cout << "  add        add token to DICT" << std::endl; 
	std::cout << "  find       try to find similar tokens in DICT" << std::endl; 
	std::cout << "  Default value: nothing" << std::endl;
}


void print_res
(
	const std::string& text, const dict_t& dict,
	const std::string& new_text, const dict_t& new_dict
)
{
	std::cout << "TEXT:" << std::endl;	
	std::cout << text << std::endl << std::endl;	
	std::cout << "DICT:" << std::endl;	
	for (const auto& [k,v] : dict)
		std::cout << k << ": " << v << std::endl;

	std::cout << std::endl << std::endl;	

	std::cout << "NEW TEXT:" << std::endl;	
	std::cout << new_text << std::endl << std::endl;	
	std::cout << "NEW DICT:" << std::endl;	
	for (const auto& [k,v] : new_dict)
		std::cout << k << ": " << v << std::endl;
}


int main(int argc, char* argv[])
{
	Method method = Method::nothing;
	
	if ( (argc != 3) && (argc != 4) )
	{
		print_help(argv);
		return 1;
	}
	

	try
	{	
		std::ifstream text_f(argv[1]);

		if ( !text_f.is_open() )
			throw std::runtime_error("Can't open TEXT file: " + std::string(argv[1]));

		std::string text{
			std::istreambuf_iterator<char>(text_f),
			std::istreambuf_iterator<char>()
		};	


		auto dict = file2dict(argv[2]);


		if ( argc == 4 )
			method = char2method(*argv[3]);


		auto [new_text, new_dict] = process_text(text, dict, method);
		
		print_res(text, dict, new_text, new_dict);
	}
	catch( const std::exception& e )
	{
		std::cerr << "Error: " << e.what() << std::endl;
		return 1;
	}	
	
	return 0;
}
