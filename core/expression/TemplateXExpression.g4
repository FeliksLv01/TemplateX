grammar TemplateXExpression;

parse       : expression EOF;
expression  : conditional;
conditional : coalesce ('?' expression ':' conditional)?;
// 不加括号时，?? 的操作数不能含 && / ||。
coalesce    : equality '??' coalesceValue | logicalOr;
coalesceValue : equality ('??' coalesceValue)?;
logicalOr   : logicalAnd ('||' logicalAnd)*;
logicalAnd  : equality ('&&' equality)*;
equality    : comparison (('==' | '!=') comparison)*;
comparison  : additive (('<' | '<=' | '>' | '>=') additive)*;
additive    : multiplicative (('+' | '-') multiplicative)*;
multiplicative : unary (('*' | '/' | '%') unary)*;
unary       : ('!' | '-' | '+') unary | postfix;
postfix     : primary ('.' Identifier | '[' expression ']' | '?.' Identifier | '?.' '[' expression ']')*;
primary     : Number
            | String
            | 'true' | 'false' | 'null'
            | Identifier ('(' arguments? ')')?
            | '(' expression ')'
            | '[' arguments? ']'
            | '{' members? '}'
            ;
arguments   : expression (',' expression)*;
members     : member (',' member)*;
member      : String ':' expression;

Identifier  : [a-zA-Z_] [a-zA-Z_0-9]*;
Number      : ('0' | [1-9] [0-9]*) ('.' [0-9]+)? ([eE] [+-]? [0-9]+)?;
String      : '"' (Escape | ~["\\\u0000-\u001F])* '"'
            | '\'' (Escape | ~['\\\u0000-\u001F])* '\'';
fragment Escape : '\\' (["'\\/bfnrt] | 'u' Hex Hex Hex Hex);
fragment Hex : [0-9a-fA-F];
Whitespace  : [ \t\r\n]+ -> skip;
