#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cctype>

/*
this is a multi line comment
*/

struct FileStats {
    int total_lines = 0;
    int blank_lines = 0;
    int comment_lines = 0;
    int code_lines = 0;

    std::vector<std::string> dependencies;
};

bool is_blank(const std::string& line) {
    for (char c : line) {
        if (!isspace(static_cast<unsigned char>(c)))
            return false;
    }

    return true;
}

// for comments
enum State {
    NORMAL,
    SINGLE_LINE,
    MULTI_LINE,
    STRING,
    CHARACTER
};

struct CommentStats {
    int total_comments = 0;
    int single_comments = 0;
    int multi_comments = 0;

    int total_length = 0;
    double avg_length = 0.0;
};

CommentStats detect_comments(const std::string& filename) {
    CommentStats stats;

    std::ifstream file(filename);

    State state = NORMAL;

    char c;
    int current_length = 0;

    while (file.get(c)) {

        switch (state) {

        case NORMAL:

            if (c == '/' && file.peek() == '/') {
                file.get(c);

                state = SINGLE_LINE;
                current_length = 2;
                stats.total_comments++;
                stats.single_comments++;
            }

            else if (c == '/' && file.peek() == '*') {
                file.get(c);

                state = MULTI_LINE;
                current_length = 2;
                stats.total_comments++;
                stats.multi_comments++;
            }

            else if (c == '"') {
                state = STRING;
            }

            else if (c == '\'') {
                state = CHARACTER;
            }

            break;

        case SINGLE_LINE:

            if (c == '\n') {
                stats.total_length += current_length;
                state = NORMAL;
                current_length = 0;
            }
            else {
                current_length++;
            }

            break;

        case MULTI_LINE:

            current_length++;

            if (c == '*' && file.peek() == '/') {
                file.get(c);
                current_length++;

                stats.total_length += current_length;

                state = NORMAL;
                current_length = 0;
            }

            break;

        case STRING:

            if (c == '\\') {
                file.get(c);
            }
            else if (c == '"') {
                state = NORMAL;
            }

            break;

        case CHARACTER:

            if (c == '\\') {
                file.get(c);
            }
            else if (c == '\'') {
                state = NORMAL;
            }

            break;
        }
    }

    // handle a single-line comment at EOF
    if (state == SINGLE_LINE || MULTI_LINE) {
        stats.total_length += current_length;
    }

    // avg comment length
    if (stats.total_comments > 0) {
        stats.avg_length =
            static_cast<double>(stats.total_length)
            / stats.total_comments;
    }

    return stats;
}



std::string remove_comments(const std::string& line, bool& in_block_comment) {
    std::string result;

    bool in_string = false;
    bool in_char = false;
    bool escape = false;

    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        char next = (i + 1 < line.size()) ? line[i + 1] : '\0';

        if (in_block_comment) {
            if (c == '*' && next == '/') {
                in_block_comment = false;
                i++;
            }
            continue;
        }

        if (in_string || in_char) {
            result += c;

            if (escape) {
                escape = false;
            }
            else if (c == '\\') {
                escape = true;
            }
            else if (in_string && c == '"') {
                in_string = false;
            }
            else if (in_char && c == '\'') {
                in_char = false;
            }

            continue;
        }

        if (c == '"') {
            in_string = true;
            result += c;
        }
        else if (c == '\'') {
            in_char = true;
            result += c;
        }
        else if (c == '/' && next == '/') {
            break;
        }
        else if (c == '/' && next == '*') {
            in_block_comment = true;
            i++;
        }
        else {
            result += c;
        }
    }

    return result;
}

bool get_depencies(const std::string& line, std::string& dependency) {
    size_t pos = 0;

    while (pos < line.size() && isspace(
        static_cast<unsigned char>(line[pos]))) {
        pos++;
    }

    if (pos >= line.size() || line[pos] != '#')
        return false;

    pos++;

    while (pos < line.size() && isspace(
        static_cast<unsigned char>(line[pos]))) {
        pos++;
    }

    if (line.compare(pos, 7, "include") != 0)
        return false;

    pos += 7;

    if (pos < line.size() &&
        !isspace(static_cast<unsigned char>(line[pos])) &&
        line[pos] != '<' && line[pos] != '"') {
        return false;
    }

    while (pos < line.size() && isspace(
        static_cast<unsigned char>(line[pos]))) {
        pos++;
    }

    if (pos >= line.size())
        return false;

    char opening = line[pos];
    char closing;

    if (opening == '<')
        closing = '>';
    else if (opening == '"')
        closing = '"';
    else
        return false;

    size_t end = line.find(closing, pos + 1);

    if (end == std::string::npos)
        return false;

    dependency = line.substr(pos + 1, end - pos - 1);

    return true;
}

FileStats analyze_file(std::ifstream& file) {
    FileStats stats;

    std::string line;
    bool in_block_comment = false;

    while (getline(file, line)) {
        stats.total_lines++;

        if (is_blank(line)) {
            stats.blank_lines++;
            continue;
        }

        std::string cleaned = remove_comments(line, in_block_comment);

        if (is_blank(cleaned)) {
            stats.comment_lines++;
            continue;
        }

        stats.code_lines++;

        std::string dependency;

        if (get_depencies(cleaned, dependency)) {
            stats.dependencies.push_back(dependency);
        }
    }

    return stats;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: loc <filename>\n";
        return 1;
    }

    std::ifstream file(argv[1]);

    if (!file.is_open()) {
        std::cerr << "Could not open file.\n";
        return 1;
    }

    FileStats stats = analyze_file(file);

    std::cout << "File: " << argv[1] << "\n";

    std::cout << "\nLine statistics:\n";
    std::cout << "\ttotal lines: " << stats.total_lines << '\n';
    std::cout << "\tcode lines: " << stats.code_lines << '\n';
    std::cout << "\tcomment lines: " << stats.comment_lines << '\n';
    std::cout << "\tblank lines: " << stats.blank_lines << '\n';

    
    std::cout << "\ntotal dependencies: "
              << stats.dependencies.size();
    std::cout << "\ndependencies found:\n";

    for (const std::string& dependency : stats.dependencies) {
        std::cout << "\t- " << dependency << '\n';
    }

    CommentStats comment_stats = detect_comments(argv[1]);

    std::cout << "Comment data:";
    std::cout << "\ttotal comments: " << comment_stats.total_comments << "\n";
    std::cout << "\tsingle-line comments: " << comment_stats.single_comments << "\n";
    std::cout << "\tmulti-line comments: " << comment_stats.multi_comments << "\n";
    std::cout << "\ttotal comment length: " << comment_stats.total_length << "\n";
    std::cout << "\tavg comment length: " << comment_stats.avg_length << std::endl;

    file.close();

    return 0;
}