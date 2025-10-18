#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int get_utf8_char_len(unsigned char c)
{
    if (c < 0x80)
        return 1; // 0xxxxxxx (ASCII)
    if ((c & 0xE0) == 0xC0)
        return 2; // 110xxxxx
    if ((c & 0xF0) == 0xE0)
        return 3; // 1110xxxx (CJK)
    if ((c & 0xF8) == 0xF0)
        return 4; // 11110xxx (ex-CJK)
    return 1;
}

std::string find_unique_placeholder(const std::string &text)
{
    const char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    const int n = 52;
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            std::string placeholder = "";
            placeholder += chars[i];
            placeholder += chars[j];
            if (text.find(placeholder) == std::string::npos)
            {
                return placeholder;
            }
        }
    }
    std::cerr << "Error: 无法找到一个唯一的 2 字母占位符。" << std::endl;
    exit(1);
}

int main(int argc, char *argv[])
{
    std::string input;

    if (argc > 1)
    {
        for (int i = 1; i < argc; ++i)
        {
            std::ifstream file(argv[i], std::ios::binary);
            if (!file)
            {
                std::cerr << "Skip file: " << argv[i] << std::endl;
                continue;
            }
            input.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            break;
        }

        if (input.empty())
        {
            std::cerr << "Error: 无法打开输入文件 '" << argv[1] << "'。" << std::endl;
            return 1;
        }
    }
    else
    {
        input.assign((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
    }

    if (input.empty())
    {
        return 0;
    }

    input.erase(std::remove(input.begin(), input.end(), '\r'), input.end());

    std::string placeholder = find_unique_placeholder(input);
    size_t placeholder_len = placeholder.length();

    std::string modified_content;
    std::vector<std::string> cjk_storage;
    modified_content.reserve(input.length());

    for (size_t i = 0; i < input.length();)
    {
        unsigned char c = static_cast<unsigned char>(input[i]);
        int len = get_utf8_char_len(c);

        if (len > 1 && i + len <= input.length())
        {
            cjk_storage.push_back(input.substr(i, len));
            modified_content += placeholder;
            i += len;
        }
        else
        {
            modified_content += input[i];
            i++;
        }
    }

    const std::string temp_in_file = ".cjk_indent_temp.in.tex";
    const std::string temp_out_file = ".cjk_indent_temp.out.tex";

    {
        std::ofstream out_file(temp_in_file);
        if (!out_file)
        {
            std::cerr << "Error: 无法创建临时输入文件 '" << temp_in_file << "'。" << std::endl;
            return 1;
        }
        out_file << modified_content;
    }

    std::string command = "latexindent " + temp_in_file + " > " + temp_out_file;

    int ret = std::system(command.c_str());

    if (ret != 0)
    {
        std::cerr << "Error: `latexindent` 命令执行失败。" << std::endl;
        std::cerr << "       请确保 `latexindent` 已安装并在您的 PATH 中。" << std::endl;
        std::remove(temp_in_file.c_str());
        return 1;
    }

    std::string formatted_content;
    {
        std::ifstream in_file(temp_out_file);
        if (!in_file)
        {
            std::cerr << "Error: 无法读取 `latexindent` 的输出文件 '" << temp_out_file << "'。" << std::endl;
            std::remove(temp_in_file.c_str());
            std::remove(temp_out_file.c_str());
            return 1;
        }
        formatted_content.assign((std::istreambuf_iterator<char>(in_file)), std::istreambuf_iterator<char>());
    }

    std::remove(temp_in_file.c_str());
    std::remove(temp_out_file.c_str());

    std::string final_content;
    size_t cjk_index = 0;
    size_t last_pos = 0;
    size_t pos = 0;

    while ((pos = formatted_content.find(placeholder, last_pos)) != std::string::npos)
    {
        final_content += formatted_content.substr(last_pos, pos - last_pos);

        if (cjk_index < cjk_storage.size())
        {
            final_content += cjk_storage[cjk_index];
            cjk_index++;
        }
        else
        {
            final_content += placeholder;
            std::cerr << "Warning: 发现的占位符数量多于原始 CJK 字符数量。" << std::endl;
        }

        last_pos = pos + placeholder_len;
    }

    final_content += formatted_content.substr(last_pos);

    if (cjk_index != cjk_storage.size())
    {
        std::cerr << "Warning: " << (cjk_storage.size() - cjk_index) << " 个 CJK 字符未被回填。"
                  << " `latexindent` 可能移除了它们。" << std::endl;
    }

    std::cout << final_content;

    return 0;
}
