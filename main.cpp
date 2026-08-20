#include <iostream>
#include <vector>
#include <cstdint>
#include <stdexcept>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <filesystem>
#include "secret.hpp"
#include "compress.hpp"
#include "decompress.hpp"

using namespace std;
namespace fs = filesystem;

namespace
{
	std::string format_size(uint64_t bytes)
	{
		static const char *units[] = {"B", "KiB", "MiB", "GiB"};
		double v = static_cast<double>(bytes);
		size_t u = 0;
		while (u + 1 < 4 && v >= 1024.0)
		{
			v /= 1024.0;
			u++;
		}
		char buf[32];
		std::snprintf(buf, sizeof(buf), "%.1f %s", v, units[u]);
		return buf;
	}
} // namespace

int main(int argc, char *argv[])
{
	try
	{
		if (argc < 2)
		{
			throw runtime_error("No arguments given");
		}

		if (strcmp(argv[1], "-c") && strcmp(argv[1], "-x") && strcmp(argv[1], "-h") && strcmp(argv[1], "-o"))
		{
			throw runtime_error("Unknown argument");
		}

		if (strcmp(argv[1], "-o") == 0)
		{
			super_secret_func();
			return 0;
		}

		if (strcmp(argv[1], "-h") == 0)
		{
			cout << "Tompressor - Huffman tree compression tool\n\n";
			cout << "Usage:\n";
			cout << "  -h                                   Show help message\n";
			cout << "  -c <output> <file1> <file2> ...      Compress files into a .tom archive\n";
			cout << "  -x <archive.tom> <directory>         Decompress archive into a directory\n";
			cout << "  -o                                   Have a bit of fun :D\n\n";
			cout << "Notes:\n";
			cout << "  The .tom extension is added automatically (output becomes output.tom)\n";
			cout << "  The output directory for -x must already exist\n\n";
			cout << "Examples:\n";
			cout << "  .\\tompressor -c archive file1.txt file2.txt\n";
			cout << "  .\\tompressor -x archive.tom ./dir\n";
			return 0;
		}

		if (strcmp(argv[1], "-c") == 0)
		{
			if (argc < 4)
			{
				throw runtime_error("Not enough arguments given");
			}

			std::string target_path = argv[2];
			std::vector<std::string> file_paths, file_names;
			for (int i = 3; i < argc; i++)
			{
				file_paths.push_back(argv[i]);
				file_names.push_back(fs::path(argv[i]).filename().string());
			}

			auto stats = compress(file_paths, file_names, target_path);
			uint64_t orig = stats.original_bits;
			uint64_t comp = stats.compressed_bits;

			cout << "original file length:   " << format_size(orig / 8) << "\n";
			cout << "compressed file length: " << format_size(comp / 8) << "\n";

			double compression = 100.0 * (comp ? comp : 1) / (orig ? orig : 1);
			cout << "\nfile compressed to ~" << floor(compression) << "% of original size\n";
		}
		else if (strcmp(argv[1], "-x") == 0)
		{
			if (argc < 4)
			{
				throw runtime_error("Not enough arguments given");
			}

			decompress(argv[2], argv[3]);
		}
	}
	catch (runtime_error err)
	{
		cerr << err.what() << "\n";
		cerr << "Consult -h if you have trouble with usage \n";
	}
	catch (exception err)
	{
		cerr << "UNEXPECTED: (run, the PC is likely to blow up!!!) " << err.what() << "\n";
	}
}