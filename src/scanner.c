#include "tree_sitter/parser.h"

enum TokenType {
    BLOCK_COMMENT,
    ASM_BODY,
    STRING_CONTENT,
    ERROR_SENTINEL,
};

static inline bool is_ascii_space(int32_t c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static bool scan_block_comment(TSLexer *lexer) {
    lexer->advance(lexer, false); // consume '/'
    if (lexer->eof(lexer) || lexer->lookahead != '*') {
        return false;
    }
    lexer->advance(lexer, false); // consume '*'

    unsigned depth = 1;
    while (depth > 0 && !lexer->eof(lexer)) {
        int32_t c = lexer->lookahead;
        if (c == '/') {
            lexer->advance(lexer, false);
            if (!lexer->eof(lexer) && lexer->lookahead == '*') {
                depth++;
                lexer->advance(lexer, false);
            }
        } else if (c == '*') {
            lexer->advance(lexer, false);
            if (!lexer->eof(lexer) && lexer->lookahead == '/') {
                depth--;
                lexer->advance(lexer, false);
            }
        } else {
            lexer->advance(lexer, false);
        }
    }

    if (depth != 0) {
        return false;
    }

    lexer->mark_end(lexer);
    lexer->result_symbol = BLOCK_COMMENT;
    return true;
}

static bool scan_asm_body(TSLexer *lexer) {
    lexer->advance(lexer, false); // consume opening '{'

    unsigned depth = 1;
    int32_t quote = 0;
    bool line_comment = false;
    bool block_comment = false;

    while (!lexer->eof(lexer)) {
        int32_t c = lexer->lookahead;

        if (line_comment) {
            if (c == '\n') {
                line_comment = false;
            }
            lexer->advance(lexer, false);
            continue;
        }

        if (block_comment) {
            lexer->advance(lexer, false);
            if (c == '*' && !lexer->eof(lexer) && lexer->lookahead == '/') {
                lexer->advance(lexer, false);
                block_comment = false;
            }
            continue;
        }

        if (quote != 0) {
            lexer->advance(lexer, false);
            if (c == '\\' && !lexer->eof(lexer)) {
                lexer->advance(lexer, false);
            } else if (c == quote) {
                quote = 0;
            }
            continue;
        }

        if (c == '/') {
            lexer->advance(lexer, false);
            if (!lexer->eof(lexer)) {
                if (lexer->lookahead == '/') {
                    lexer->advance(lexer, false);
                    line_comment = true;
                } else if (lexer->lookahead == '*') {
                    lexer->advance(lexer, false);
                    block_comment = true;
                }
            }
            continue;
        }

        if (c == '#') {
            lexer->advance(lexer, false);
            if (!lexer->eof(lexer)) {
                int32_t nx = lexer->lookahead;
                // AArch64 immediate operands look like #0, #-8, #+4, #:lo12:sym.
                bool is_aarch64_imm = (nx >= '0' && nx <= '9') || nx == '-' || nx == '+' || nx == ':';
                if (!is_aarch64_imm) {
                    line_comment = true;
                }
            }
            continue;
        }

        if (c == '"' || c == '\'') {
            quote = c;
            lexer->advance(lexer, false);
            continue;
        }

        if (c == '{') {
            depth++;
            lexer->advance(lexer, false);
            continue;
        }

        if (c == '}') {
            depth--;
            lexer->advance(lexer, false);
            if (depth == 0) {
                lexer->mark_end(lexer);
                lexer->result_symbol = ASM_BODY;
                return true;
            }
            continue;
        }

        lexer->advance(lexer, false);
    }

    return false;
}

static bool scan_string_content(TSLexer *lexer) {
    bool has_content = false;
    while (!lexer->eof(lexer)) {
        int32_t c = lexer->lookahead;
        if (c == '"' || c == '\\' || c == '\r' || c == '\n') {
            break;
        }
        has_content = true;
        lexer->advance(lexer, false);
    }
    if (!has_content) {
        return false;
    }
    lexer->mark_end(lexer);
    lexer->result_symbol = STRING_CONTENT;
    return true;
}

void *tree_sitter_ocean_external_scanner_create(void) {
    return NULL;
}

void tree_sitter_ocean_external_scanner_destroy(void *payload) {
    (void)payload;
}

unsigned tree_sitter_ocean_external_scanner_serialize(void *payload, char *buffer) {
    (void)payload;
    (void)buffer;
    return 0;
}

void tree_sitter_ocean_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
    (void)payload;
    (void)buffer;
    (void)length;
}

bool tree_sitter_ocean_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    (void)payload;

    if (!valid_symbols[ERROR_SENTINEL] && valid_symbols[STRING_CONTENT]) {
        return scan_string_content(lexer);
    }

    while (!lexer->eof(lexer) && is_ascii_space(lexer->lookahead)) {
        lexer->advance(lexer, true);
    }

    if (valid_symbols[BLOCK_COMMENT] && lexer->lookahead == '/') {
        if (scan_block_comment(lexer)) {
            return true;
        }
        return false;
    }

    if (!valid_symbols[ERROR_SENTINEL] && valid_symbols[ASM_BODY] && lexer->lookahead == '{') {
        return scan_asm_body(lexer);
    }

    return false;
}
