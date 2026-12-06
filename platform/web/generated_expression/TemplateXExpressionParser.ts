// Generated from core/expression/TemplateXExpression.g4 by ANTLR 4.13.2
// noinspection ES6UnusedImports,JSUnusedGlobalSymbols,JSUnusedLocalSymbols

import {
  ATN,
  ATNDeserializer,
  DecisionState,
  DFA,
  FailedPredicateException,
  RecognitionException,
  NoViableAltException,
  BailErrorStrategy,
  Parser,
  ParserATNSimulator,
  RuleContext,
  ParserRuleContext,
  PredictionMode,
  PredictionContextCache,
  TerminalNode,
  RuleNode,
  Token,
  TokenStream,
  Interval,
  IntervalSet,
} from 'antlr4';
// for running tests with parameters, TODO: discuss strategy for typed parameters in CI
// eslint-disable-next-line no-unused-vars
type int = number;

export default class TemplateXExpressionParser extends Parser {
  public static readonly T__0 = 1;
  public static readonly T__1 = 2;
  public static readonly T__2 = 3;
  public static readonly T__3 = 4;
  public static readonly T__4 = 5;
  public static readonly T__5 = 6;
  public static readonly T__6 = 7;
  public static readonly T__7 = 8;
  public static readonly T__8 = 9;
  public static readonly T__9 = 10;
  public static readonly T__10 = 11;
  public static readonly T__11 = 12;
  public static readonly T__12 = 13;
  public static readonly T__13 = 14;
  public static readonly T__14 = 15;
  public static readonly T__15 = 16;
  public static readonly T__16 = 17;
  public static readonly T__17 = 18;
  public static readonly T__18 = 19;
  public static readonly T__19 = 20;
  public static readonly T__20 = 21;
  public static readonly T__21 = 22;
  public static readonly T__22 = 23;
  public static readonly T__23 = 24;
  public static readonly T__24 = 25;
  public static readonly T__25 = 26;
  public static readonly T__26 = 27;
  public static readonly T__27 = 28;
  public static readonly T__28 = 29;
  public static readonly Identifier = 30;
  public static readonly Number = 31;
  public static readonly String = 32;
  public static readonly Whitespace = 33;
  public static override readonly EOF = Token.EOF;
  public static readonly RULE_parse = 0;
  public static readonly RULE_expression = 1;
  public static readonly RULE_conditional = 2;
  public static readonly RULE_coalesce = 3;
  public static readonly RULE_coalesceValue = 4;
  public static readonly RULE_logicalOr = 5;
  public static readonly RULE_logicalAnd = 6;
  public static readonly RULE_equality = 7;
  public static readonly RULE_comparison = 8;
  public static readonly RULE_additive = 9;
  public static readonly RULE_multiplicative = 10;
  public static readonly RULE_unary = 11;
  public static readonly RULE_postfix = 12;
  public static readonly RULE_primary = 13;
  public static readonly RULE_arguments = 14;
  public static readonly RULE_members = 15;
  public static readonly RULE_member = 16;
  public static readonly literalNames: (string | null)[] = [
    null,
    "'?'",
    "':'",
    "'??'",
    "'||'",
    "'&&'",
    "'=='",
    "'!='",
    "'<'",
    "'<='",
    "'>'",
    "'>='",
    "'+'",
    "'-'",
    "'*'",
    "'/'",
    "'%'",
    "'!'",
    "'.'",
    "'['",
    "']'",
    "'?.'",
    "'true'",
    "'false'",
    "'null'",
    "'('",
    "')'",
    "'{'",
    "'}'",
    "','",
  ];
  public static readonly symbolicNames: (string | null)[] = [
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    null,
    'Identifier',
    'Number',
    'String',
    'Whitespace',
  ];
  // tslint:disable:no-trailing-whitespace
  public static readonly ruleNames: string[] = [
    'parse',
    'expression',
    'conditional',
    'coalesce',
    'coalesceValue',
    'logicalOr',
    'logicalAnd',
    'equality',
    'comparison',
    'additive',
    'multiplicative',
    'unary',
    'postfix',
    'primary',
    'arguments',
    'members',
    'member',
  ];
  public get grammarFileName(): string {
    return 'TemplateXExpression.g4';
  }
  public get literalNames(): (string | null)[] {
    return TemplateXExpressionParser.literalNames;
  }
  public get symbolicNames(): (string | null)[] {
    return TemplateXExpressionParser.symbolicNames;
  }
  public get ruleNames(): string[] {
    return TemplateXExpressionParser.ruleNames;
  }
  public get serializedATN(): number[] {
    return TemplateXExpressionParser._serializedATN;
  }

  protected createFailedPredicateException(predicate?: string, message?: string): FailedPredicateException {
    return new FailedPredicateException(this, predicate, message);
  }

  constructor(input: TokenStream) {
    super(input);
    this._interp = new ParserATNSimulator(
      this,
      TemplateXExpressionParser._ATN,
      TemplateXExpressionParser.DecisionsToDFA,
      new PredictionContextCache(),
    );
  }
  // @RuleVersion(0)
  public parse(): ParseContext {
    let localctx: ParseContext = new ParseContext(this, this._ctx, this.state);
    this.enterRule(localctx, 0, TemplateXExpressionParser.RULE_parse);
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 34;
        this.expression();
        this.state = 35;
        this.match(TemplateXExpressionParser.EOF);
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public expression(): ExpressionContext {
    let localctx: ExpressionContext = new ExpressionContext(this, this._ctx, this.state);
    this.enterRule(localctx, 2, TemplateXExpressionParser.RULE_expression);
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 37;
        this.conditional();
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public conditional(): ConditionalContext {
    let localctx: ConditionalContext = new ConditionalContext(this, this._ctx, this.state);
    this.enterRule(localctx, 4, TemplateXExpressionParser.RULE_conditional);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 39;
        this.coalesce();
        this.state = 45;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        if (_la === 1) {
          {
            this.state = 40;
            this.match(TemplateXExpressionParser.T__0);
            this.state = 41;
            this.expression();
            this.state = 42;
            this.match(TemplateXExpressionParser.T__1);
            this.state = 43;
            this.conditional();
          }
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public coalesce(): CoalesceContext {
    let localctx: CoalesceContext = new CoalesceContext(this, this._ctx, this.state);
    this.enterRule(localctx, 6, TemplateXExpressionParser.RULE_coalesce);
    try {
      this.state = 52;
      this._errHandler.sync(this);
      switch (this._interp.adaptivePredict(this._input, 1, this._ctx)) {
        case 1:
          this.enterOuterAlt(localctx, 1);
          {
            this.state = 47;
            this.equality();
            this.state = 48;
            this.match(TemplateXExpressionParser.T__2);
            this.state = 49;
            this.coalesceValue();
          }
          break;
        case 2:
          this.enterOuterAlt(localctx, 2);
          {
            this.state = 51;
            this.logicalOr();
          }
          break;
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public coalesceValue(): CoalesceValueContext {
    let localctx: CoalesceValueContext = new CoalesceValueContext(this, this._ctx, this.state);
    this.enterRule(localctx, 8, TemplateXExpressionParser.RULE_coalesceValue);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 54;
        this.equality();
        this.state = 57;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        if (_la === 3) {
          {
            this.state = 55;
            this.match(TemplateXExpressionParser.T__2);
            this.state = 56;
            this.coalesceValue();
          }
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public logicalOr(): LogicalOrContext {
    let localctx: LogicalOrContext = new LogicalOrContext(this, this._ctx, this.state);
    this.enterRule(localctx, 10, TemplateXExpressionParser.RULE_logicalOr);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 59;
        this.logicalAnd();
        this.state = 64;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        while (_la === 4) {
          {
            {
              this.state = 60;
              this.match(TemplateXExpressionParser.T__3);
              this.state = 61;
              this.logicalAnd();
            }
          }
          this.state = 66;
          this._errHandler.sync(this);
          _la = this._input.LA(1);
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public logicalAnd(): LogicalAndContext {
    let localctx: LogicalAndContext = new LogicalAndContext(this, this._ctx, this.state);
    this.enterRule(localctx, 12, TemplateXExpressionParser.RULE_logicalAnd);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 67;
        this.equality();
        this.state = 72;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        while (_la === 5) {
          {
            {
              this.state = 68;
              this.match(TemplateXExpressionParser.T__4);
              this.state = 69;
              this.equality();
            }
          }
          this.state = 74;
          this._errHandler.sync(this);
          _la = this._input.LA(1);
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public equality(): EqualityContext {
    let localctx: EqualityContext = new EqualityContext(this, this._ctx, this.state);
    this.enterRule(localctx, 14, TemplateXExpressionParser.RULE_equality);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 75;
        this.comparison();
        this.state = 80;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        while (_la === 6 || _la === 7) {
          {
            {
              this.state = 76;
              _la = this._input.LA(1);
              if (!(_la === 6 || _la === 7)) {
                this._errHandler.recoverInline(this);
              } else {
                this._errHandler.reportMatch(this);
                this.consume();
              }
              this.state = 77;
              this.comparison();
            }
          }
          this.state = 82;
          this._errHandler.sync(this);
          _la = this._input.LA(1);
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public comparison(): ComparisonContext {
    let localctx: ComparisonContext = new ComparisonContext(this, this._ctx, this.state);
    this.enterRule(localctx, 16, TemplateXExpressionParser.RULE_comparison);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 83;
        this.additive();
        this.state = 88;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        while ((_la & ~0x1f) === 0 && ((1 << _la) & 3840) !== 0) {
          {
            {
              this.state = 84;
              _la = this._input.LA(1);
              if (!((_la & ~0x1f) === 0 && ((1 << _la) & 3840) !== 0)) {
                this._errHandler.recoverInline(this);
              } else {
                this._errHandler.reportMatch(this);
                this.consume();
              }
              this.state = 85;
              this.additive();
            }
          }
          this.state = 90;
          this._errHandler.sync(this);
          _la = this._input.LA(1);
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public additive(): AdditiveContext {
    let localctx: AdditiveContext = new AdditiveContext(this, this._ctx, this.state);
    this.enterRule(localctx, 18, TemplateXExpressionParser.RULE_additive);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 91;
        this.multiplicative();
        this.state = 96;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        while (_la === 12 || _la === 13) {
          {
            {
              this.state = 92;
              _la = this._input.LA(1);
              if (!(_la === 12 || _la === 13)) {
                this._errHandler.recoverInline(this);
              } else {
                this._errHandler.reportMatch(this);
                this.consume();
              }
              this.state = 93;
              this.multiplicative();
            }
          }
          this.state = 98;
          this._errHandler.sync(this);
          _la = this._input.LA(1);
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public multiplicative(): MultiplicativeContext {
    let localctx: MultiplicativeContext = new MultiplicativeContext(this, this._ctx, this.state);
    this.enterRule(localctx, 20, TemplateXExpressionParser.RULE_multiplicative);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 99;
        this.unary();
        this.state = 104;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        while ((_la & ~0x1f) === 0 && ((1 << _la) & 114688) !== 0) {
          {
            {
              this.state = 100;
              _la = this._input.LA(1);
              if (!((_la & ~0x1f) === 0 && ((1 << _la) & 114688) !== 0)) {
                this._errHandler.recoverInline(this);
              } else {
                this._errHandler.reportMatch(this);
                this.consume();
              }
              this.state = 101;
              this.unary();
            }
          }
          this.state = 106;
          this._errHandler.sync(this);
          _la = this._input.LA(1);
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public unary(): UnaryContext {
    let localctx: UnaryContext = new UnaryContext(this, this._ctx, this.state);
    this.enterRule(localctx, 22, TemplateXExpressionParser.RULE_unary);
    let _la: number;
    try {
      this.state = 110;
      this._errHandler.sync(this);
      switch (this._input.LA(1)) {
        case 12:
        case 13:
        case 17:
          this.enterOuterAlt(localctx, 1);
          {
            this.state = 107;
            _la = this._input.LA(1);
            if (!((_la & ~0x1f) === 0 && ((1 << _la) & 143360) !== 0)) {
              this._errHandler.recoverInline(this);
            } else {
              this._errHandler.reportMatch(this);
              this.consume();
            }
            this.state = 108;
            this.unary();
          }
          break;
        case 19:
        case 22:
        case 23:
        case 24:
        case 25:
        case 27:
        case 30:
        case 31:
        case 32:
          this.enterOuterAlt(localctx, 2);
          {
            this.state = 109;
            this.postfix();
          }
          break;
        default:
          throw new NoViableAltException(this);
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public postfix(): PostfixContext {
    let localctx: PostfixContext = new PostfixContext(this, this._ctx, this.state);
    this.enterRule(localctx, 24, TemplateXExpressionParser.RULE_postfix);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 112;
        this.primary();
        this.state = 128;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        while ((_la & ~0x1f) === 0 && ((1 << _la) & 2883584) !== 0) {
          {
            this.state = 126;
            this._errHandler.sync(this);
            switch (this._interp.adaptivePredict(this._input, 10, this._ctx)) {
              case 1:
                {
                  this.state = 113;
                  this.match(TemplateXExpressionParser.T__17);
                  this.state = 114;
                  this.match(TemplateXExpressionParser.Identifier);
                }
                break;
              case 2:
                {
                  this.state = 115;
                  this.match(TemplateXExpressionParser.T__18);
                  this.state = 116;
                  this.expression();
                  this.state = 117;
                  this.match(TemplateXExpressionParser.T__19);
                }
                break;
              case 3:
                {
                  this.state = 119;
                  this.match(TemplateXExpressionParser.T__20);
                  this.state = 120;
                  this.match(TemplateXExpressionParser.Identifier);
                }
                break;
              case 4:
                {
                  this.state = 121;
                  this.match(TemplateXExpressionParser.T__20);
                  this.state = 122;
                  this.match(TemplateXExpressionParser.T__18);
                  this.state = 123;
                  this.expression();
                  this.state = 124;
                  this.match(TemplateXExpressionParser.T__19);
                }
                break;
            }
          }
          this.state = 130;
          this._errHandler.sync(this);
          _la = this._input.LA(1);
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public primary(): PrimaryContext {
    let localctx: PrimaryContext = new PrimaryContext(this, this._ctx, this.state);
    this.enterRule(localctx, 26, TemplateXExpressionParser.RULE_primary);
    let _la: number;
    try {
      this.state = 158;
      this._errHandler.sync(this);
      switch (this._input.LA(1)) {
        case 31:
          this.enterOuterAlt(localctx, 1);
          {
            this.state = 131;
            this.match(TemplateXExpressionParser.Number);
          }
          break;
        case 32:
          this.enterOuterAlt(localctx, 2);
          {
            this.state = 132;
            this.match(TemplateXExpressionParser.String);
          }
          break;
        case 22:
          this.enterOuterAlt(localctx, 3);
          {
            this.state = 133;
            this.match(TemplateXExpressionParser.T__21);
          }
          break;
        case 23:
          this.enterOuterAlt(localctx, 4);
          {
            this.state = 134;
            this.match(TemplateXExpressionParser.T__22);
          }
          break;
        case 24:
          this.enterOuterAlt(localctx, 5);
          {
            this.state = 135;
            this.match(TemplateXExpressionParser.T__23);
          }
          break;
        case 30:
          this.enterOuterAlt(localctx, 6);
          {
            this.state = 136;
            this.match(TemplateXExpressionParser.Identifier);
            this.state = 142;
            this._errHandler.sync(this);
            _la = this._input.LA(1);
            if (_la === 25) {
              {
                this.state = 137;
                this.match(TemplateXExpressionParser.T__24);
                this.state = 139;
                this._errHandler.sync(this);
                _la = this._input.LA(1);
                if (((_la - 12) & ~0x1f) === 0 && ((1 << (_la - 12)) & 1883299) !== 0) {
                  {
                    this.state = 138;
                    this.arguments();
                  }
                }

                this.state = 141;
                this.match(TemplateXExpressionParser.T__25);
              }
            }
          }
          break;
        case 25:
          this.enterOuterAlt(localctx, 7);
          {
            this.state = 144;
            this.match(TemplateXExpressionParser.T__24);
            this.state = 145;
            this.expression();
            this.state = 146;
            this.match(TemplateXExpressionParser.T__25);
          }
          break;
        case 19:
          this.enterOuterAlt(localctx, 8);
          {
            this.state = 148;
            this.match(TemplateXExpressionParser.T__18);
            this.state = 150;
            this._errHandler.sync(this);
            _la = this._input.LA(1);
            if (((_la - 12) & ~0x1f) === 0 && ((1 << (_la - 12)) & 1883299) !== 0) {
              {
                this.state = 149;
                this.arguments();
              }
            }

            this.state = 152;
            this.match(TemplateXExpressionParser.T__19);
          }
          break;
        case 27:
          this.enterOuterAlt(localctx, 9);
          {
            this.state = 153;
            this.match(TemplateXExpressionParser.T__26);
            this.state = 155;
            this._errHandler.sync(this);
            _la = this._input.LA(1);
            if (_la === 32) {
              {
                this.state = 154;
                this.members();
              }
            }

            this.state = 157;
            this.match(TemplateXExpressionParser.T__27);
          }
          break;
        default:
          throw new NoViableAltException(this);
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public arguments(): ArgumentsContext {
    let localctx: ArgumentsContext = new ArgumentsContext(this, this._ctx, this.state);
    this.enterRule(localctx, 28, TemplateXExpressionParser.RULE_arguments);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 160;
        this.expression();
        this.state = 165;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        while (_la === 29) {
          {
            {
              this.state = 161;
              this.match(TemplateXExpressionParser.T__28);
              this.state = 162;
              this.expression();
            }
          }
          this.state = 167;
          this._errHandler.sync(this);
          _la = this._input.LA(1);
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public members(): MembersContext {
    let localctx: MembersContext = new MembersContext(this, this._ctx, this.state);
    this.enterRule(localctx, 30, TemplateXExpressionParser.RULE_members);
    let _la: number;
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 168;
        this.member();
        this.state = 173;
        this._errHandler.sync(this);
        _la = this._input.LA(1);
        while (_la === 29) {
          {
            {
              this.state = 169;
              this.match(TemplateXExpressionParser.T__28);
              this.state = 170;
              this.member();
            }
          }
          this.state = 175;
          this._errHandler.sync(this);
          _la = this._input.LA(1);
        }
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }
  // @RuleVersion(0)
  public member(): MemberContext {
    let localctx: MemberContext = new MemberContext(this, this._ctx, this.state);
    this.enterRule(localctx, 32, TemplateXExpressionParser.RULE_member);
    try {
      this.enterOuterAlt(localctx, 1);
      {
        this.state = 176;
        this.match(TemplateXExpressionParser.String);
        this.state = 177;
        this.match(TemplateXExpressionParser.T__1);
        this.state = 178;
        this.expression();
      }
    } catch (re) {
      if (re instanceof RecognitionException) {
        localctx.exception = re;
        this._errHandler.reportError(this, re);
        this._errHandler.recover(this, re);
      } else {
        throw re;
      }
    } finally {
      this.exitRule();
    }
    return localctx;
  }

  public static readonly _serializedATN: number[] = [
    4, 1, 33, 181, 2, 0, 7, 0, 2, 1, 7, 1, 2, 2, 7, 2, 2, 3, 7, 3, 2, 4, 7, 4, 2, 5, 7, 5, 2, 6, 7, 6, 2, 7, 7, 7, 2, 8,
    7, 8, 2, 9, 7, 9, 2, 10, 7, 10, 2, 11, 7, 11, 2, 12, 7, 12, 2, 13, 7, 13, 2, 14, 7, 14, 2, 15, 7, 15, 2, 16, 7, 16,
    1, 0, 1, 0, 1, 0, 1, 1, 1, 1, 1, 2, 1, 2, 1, 2, 1, 2, 1, 2, 1, 2, 3, 2, 46, 8, 2, 1, 3, 1, 3, 1, 3, 1, 3, 1, 3, 3,
    3, 53, 8, 3, 1, 4, 1, 4, 1, 4, 3, 4, 58, 8, 4, 1, 5, 1, 5, 1, 5, 5, 5, 63, 8, 5, 10, 5, 12, 5, 66, 9, 5, 1, 6, 1, 6,
    1, 6, 5, 6, 71, 8, 6, 10, 6, 12, 6, 74, 9, 6, 1, 7, 1, 7, 1, 7, 5, 7, 79, 8, 7, 10, 7, 12, 7, 82, 9, 7, 1, 8, 1, 8,
    1, 8, 5, 8, 87, 8, 8, 10, 8, 12, 8, 90, 9, 8, 1, 9, 1, 9, 1, 9, 5, 9, 95, 8, 9, 10, 9, 12, 9, 98, 9, 9, 1, 10, 1,
    10, 1, 10, 5, 10, 103, 8, 10, 10, 10, 12, 10, 106, 9, 10, 1, 11, 1, 11, 1, 11, 3, 11, 111, 8, 11, 1, 12, 1, 12, 1,
    12, 1, 12, 1, 12, 1, 12, 1, 12, 1, 12, 1, 12, 1, 12, 1, 12, 1, 12, 1, 12, 1, 12, 5, 12, 127, 8, 12, 10, 12, 12, 12,
    130, 9, 12, 1, 13, 1, 13, 1, 13, 1, 13, 1, 13, 1, 13, 1, 13, 1, 13, 3, 13, 140, 8, 13, 1, 13, 3, 13, 143, 8, 13, 1,
    13, 1, 13, 1, 13, 1, 13, 1, 13, 1, 13, 3, 13, 151, 8, 13, 1, 13, 1, 13, 1, 13, 3, 13, 156, 8, 13, 1, 13, 3, 13, 159,
    8, 13, 1, 14, 1, 14, 1, 14, 5, 14, 164, 8, 14, 10, 14, 12, 14, 167, 9, 14, 1, 15, 1, 15, 1, 15, 5, 15, 172, 8, 15,
    10, 15, 12, 15, 175, 9, 15, 1, 16, 1, 16, 1, 16, 1, 16, 1, 16, 0, 0, 17, 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22,
    24, 26, 28, 30, 32, 0, 5, 1, 0, 6, 7, 1, 0, 8, 11, 1, 0, 12, 13, 1, 0, 14, 16, 2, 0, 12, 13, 17, 17, 191, 0, 34, 1,
    0, 0, 0, 2, 37, 1, 0, 0, 0, 4, 39, 1, 0, 0, 0, 6, 52, 1, 0, 0, 0, 8, 54, 1, 0, 0, 0, 10, 59, 1, 0, 0, 0, 12, 67, 1,
    0, 0, 0, 14, 75, 1, 0, 0, 0, 16, 83, 1, 0, 0, 0, 18, 91, 1, 0, 0, 0, 20, 99, 1, 0, 0, 0, 22, 110, 1, 0, 0, 0, 24,
    112, 1, 0, 0, 0, 26, 158, 1, 0, 0, 0, 28, 160, 1, 0, 0, 0, 30, 168, 1, 0, 0, 0, 32, 176, 1, 0, 0, 0, 34, 35, 3, 2,
    1, 0, 35, 36, 5, 0, 0, 1, 36, 1, 1, 0, 0, 0, 37, 38, 3, 4, 2, 0, 38, 3, 1, 0, 0, 0, 39, 45, 3, 6, 3, 0, 40, 41, 5,
    1, 0, 0, 41, 42, 3, 2, 1, 0, 42, 43, 5, 2, 0, 0, 43, 44, 3, 4, 2, 0, 44, 46, 1, 0, 0, 0, 45, 40, 1, 0, 0, 0, 45, 46,
    1, 0, 0, 0, 46, 5, 1, 0, 0, 0, 47, 48, 3, 14, 7, 0, 48, 49, 5, 3, 0, 0, 49, 50, 3, 8, 4, 0, 50, 53, 1, 0, 0, 0, 51,
    53, 3, 10, 5, 0, 52, 47, 1, 0, 0, 0, 52, 51, 1, 0, 0, 0, 53, 7, 1, 0, 0, 0, 54, 57, 3, 14, 7, 0, 55, 56, 5, 3, 0, 0,
    56, 58, 3, 8, 4, 0, 57, 55, 1, 0, 0, 0, 57, 58, 1, 0, 0, 0, 58, 9, 1, 0, 0, 0, 59, 64, 3, 12, 6, 0, 60, 61, 5, 4, 0,
    0, 61, 63, 3, 12, 6, 0, 62, 60, 1, 0, 0, 0, 63, 66, 1, 0, 0, 0, 64, 62, 1, 0, 0, 0, 64, 65, 1, 0, 0, 0, 65, 11, 1,
    0, 0, 0, 66, 64, 1, 0, 0, 0, 67, 72, 3, 14, 7, 0, 68, 69, 5, 5, 0, 0, 69, 71, 3, 14, 7, 0, 70, 68, 1, 0, 0, 0, 71,
    74, 1, 0, 0, 0, 72, 70, 1, 0, 0, 0, 72, 73, 1, 0, 0, 0, 73, 13, 1, 0, 0, 0, 74, 72, 1, 0, 0, 0, 75, 80, 3, 16, 8, 0,
    76, 77, 7, 0, 0, 0, 77, 79, 3, 16, 8, 0, 78, 76, 1, 0, 0, 0, 79, 82, 1, 0, 0, 0, 80, 78, 1, 0, 0, 0, 80, 81, 1, 0,
    0, 0, 81, 15, 1, 0, 0, 0, 82, 80, 1, 0, 0, 0, 83, 88, 3, 18, 9, 0, 84, 85, 7, 1, 0, 0, 85, 87, 3, 18, 9, 0, 86, 84,
    1, 0, 0, 0, 87, 90, 1, 0, 0, 0, 88, 86, 1, 0, 0, 0, 88, 89, 1, 0, 0, 0, 89, 17, 1, 0, 0, 0, 90, 88, 1, 0, 0, 0, 91,
    96, 3, 20, 10, 0, 92, 93, 7, 2, 0, 0, 93, 95, 3, 20, 10, 0, 94, 92, 1, 0, 0, 0, 95, 98, 1, 0, 0, 0, 96, 94, 1, 0, 0,
    0, 96, 97, 1, 0, 0, 0, 97, 19, 1, 0, 0, 0, 98, 96, 1, 0, 0, 0, 99, 104, 3, 22, 11, 0, 100, 101, 7, 3, 0, 0, 101,
    103, 3, 22, 11, 0, 102, 100, 1, 0, 0, 0, 103, 106, 1, 0, 0, 0, 104, 102, 1, 0, 0, 0, 104, 105, 1, 0, 0, 0, 105, 21,
    1, 0, 0, 0, 106, 104, 1, 0, 0, 0, 107, 108, 7, 4, 0, 0, 108, 111, 3, 22, 11, 0, 109, 111, 3, 24, 12, 0, 110, 107, 1,
    0, 0, 0, 110, 109, 1, 0, 0, 0, 111, 23, 1, 0, 0, 0, 112, 128, 3, 26, 13, 0, 113, 114, 5, 18, 0, 0, 114, 127, 5, 30,
    0, 0, 115, 116, 5, 19, 0, 0, 116, 117, 3, 2, 1, 0, 117, 118, 5, 20, 0, 0, 118, 127, 1, 0, 0, 0, 119, 120, 5, 21, 0,
    0, 120, 127, 5, 30, 0, 0, 121, 122, 5, 21, 0, 0, 122, 123, 5, 19, 0, 0, 123, 124, 3, 2, 1, 0, 124, 125, 5, 20, 0, 0,
    125, 127, 1, 0, 0, 0, 126, 113, 1, 0, 0, 0, 126, 115, 1, 0, 0, 0, 126, 119, 1, 0, 0, 0, 126, 121, 1, 0, 0, 0, 127,
    130, 1, 0, 0, 0, 128, 126, 1, 0, 0, 0, 128, 129, 1, 0, 0, 0, 129, 25, 1, 0, 0, 0, 130, 128, 1, 0, 0, 0, 131, 159, 5,
    31, 0, 0, 132, 159, 5, 32, 0, 0, 133, 159, 5, 22, 0, 0, 134, 159, 5, 23, 0, 0, 135, 159, 5, 24, 0, 0, 136, 142, 5,
    30, 0, 0, 137, 139, 5, 25, 0, 0, 138, 140, 3, 28, 14, 0, 139, 138, 1, 0, 0, 0, 139, 140, 1, 0, 0, 0, 140, 141, 1, 0,
    0, 0, 141, 143, 5, 26, 0, 0, 142, 137, 1, 0, 0, 0, 142, 143, 1, 0, 0, 0, 143, 159, 1, 0, 0, 0, 144, 145, 5, 25, 0,
    0, 145, 146, 3, 2, 1, 0, 146, 147, 5, 26, 0, 0, 147, 159, 1, 0, 0, 0, 148, 150, 5, 19, 0, 0, 149, 151, 3, 28, 14, 0,
    150, 149, 1, 0, 0, 0, 150, 151, 1, 0, 0, 0, 151, 152, 1, 0, 0, 0, 152, 159, 5, 20, 0, 0, 153, 155, 5, 27, 0, 0, 154,
    156, 3, 30, 15, 0, 155, 154, 1, 0, 0, 0, 155, 156, 1, 0, 0, 0, 156, 157, 1, 0, 0, 0, 157, 159, 5, 28, 0, 0, 158,
    131, 1, 0, 0, 0, 158, 132, 1, 0, 0, 0, 158, 133, 1, 0, 0, 0, 158, 134, 1, 0, 0, 0, 158, 135, 1, 0, 0, 0, 158, 136,
    1, 0, 0, 0, 158, 144, 1, 0, 0, 0, 158, 148, 1, 0, 0, 0, 158, 153, 1, 0, 0, 0, 159, 27, 1, 0, 0, 0, 160, 165, 3, 2,
    1, 0, 161, 162, 5, 29, 0, 0, 162, 164, 3, 2, 1, 0, 163, 161, 1, 0, 0, 0, 164, 167, 1, 0, 0, 0, 165, 163, 1, 0, 0, 0,
    165, 166, 1, 0, 0, 0, 166, 29, 1, 0, 0, 0, 167, 165, 1, 0, 0, 0, 168, 173, 3, 32, 16, 0, 169, 170, 5, 29, 0, 0, 170,
    172, 3, 32, 16, 0, 171, 169, 1, 0, 0, 0, 172, 175, 1, 0, 0, 0, 173, 171, 1, 0, 0, 0, 173, 174, 1, 0, 0, 0, 174, 31,
    1, 0, 0, 0, 175, 173, 1, 0, 0, 0, 176, 177, 5, 32, 0, 0, 177, 178, 5, 2, 0, 0, 178, 179, 3, 2, 1, 0, 179, 33, 1, 0,
    0, 0, 19, 45, 52, 57, 64, 72, 80, 88, 96, 104, 110, 126, 128, 139, 142, 150, 155, 158, 165, 173,
  ];

  private static __ATN: ATN;
  public static get _ATN(): ATN {
    if (!TemplateXExpressionParser.__ATN) {
      TemplateXExpressionParser.__ATN = new ATNDeserializer().deserialize(TemplateXExpressionParser._serializedATN);
    }

    return TemplateXExpressionParser.__ATN;
  }

  static DecisionsToDFA = TemplateXExpressionParser._ATN.decisionToState.map(
    (ds: DecisionState, index: number) => new DFA(ds, index),
  );
}

export class ParseContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public expression(): ExpressionContext {
    return this.getTypedRuleContext(ExpressionContext, 0) as ExpressionContext;
  }
  public EOF(): TerminalNode {
    return this.getToken(TemplateXExpressionParser.EOF, 0);
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_parse;
  }
}

export class ExpressionContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public conditional(): ConditionalContext {
    return this.getTypedRuleContext(ConditionalContext, 0) as ConditionalContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_expression;
  }
}

export class ConditionalContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public coalesce(): CoalesceContext {
    return this.getTypedRuleContext(CoalesceContext, 0) as CoalesceContext;
  }
  public expression(): ExpressionContext {
    return this.getTypedRuleContext(ExpressionContext, 0) as ExpressionContext;
  }
  public conditional(): ConditionalContext {
    return this.getTypedRuleContext(ConditionalContext, 0) as ConditionalContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_conditional;
  }
}

export class CoalesceContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public equality(): EqualityContext {
    return this.getTypedRuleContext(EqualityContext, 0) as EqualityContext;
  }
  public coalesceValue(): CoalesceValueContext {
    return this.getTypedRuleContext(CoalesceValueContext, 0) as CoalesceValueContext;
  }
  public logicalOr(): LogicalOrContext {
    return this.getTypedRuleContext(LogicalOrContext, 0) as LogicalOrContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_coalesce;
  }
}

export class CoalesceValueContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public equality(): EqualityContext {
    return this.getTypedRuleContext(EqualityContext, 0) as EqualityContext;
  }
  public coalesceValue(): CoalesceValueContext {
    return this.getTypedRuleContext(CoalesceValueContext, 0) as CoalesceValueContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_coalesceValue;
  }
}

export class LogicalOrContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public logicalAnd_list(): LogicalAndContext[] {
    return this.getTypedRuleContexts(LogicalAndContext) as LogicalAndContext[];
  }
  public logicalAnd(i: number): LogicalAndContext {
    return this.getTypedRuleContext(LogicalAndContext, i) as LogicalAndContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_logicalOr;
  }
}

export class LogicalAndContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public equality_list(): EqualityContext[] {
    return this.getTypedRuleContexts(EqualityContext) as EqualityContext[];
  }
  public equality(i: number): EqualityContext {
    return this.getTypedRuleContext(EqualityContext, i) as EqualityContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_logicalAnd;
  }
}

export class EqualityContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public comparison_list(): ComparisonContext[] {
    return this.getTypedRuleContexts(ComparisonContext) as ComparisonContext[];
  }
  public comparison(i: number): ComparisonContext {
    return this.getTypedRuleContext(ComparisonContext, i) as ComparisonContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_equality;
  }
}

export class ComparisonContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public additive_list(): AdditiveContext[] {
    return this.getTypedRuleContexts(AdditiveContext) as AdditiveContext[];
  }
  public additive(i: number): AdditiveContext {
    return this.getTypedRuleContext(AdditiveContext, i) as AdditiveContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_comparison;
  }
}

export class AdditiveContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public multiplicative_list(): MultiplicativeContext[] {
    return this.getTypedRuleContexts(MultiplicativeContext) as MultiplicativeContext[];
  }
  public multiplicative(i: number): MultiplicativeContext {
    return this.getTypedRuleContext(MultiplicativeContext, i) as MultiplicativeContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_additive;
  }
}

export class MultiplicativeContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public unary_list(): UnaryContext[] {
    return this.getTypedRuleContexts(UnaryContext) as UnaryContext[];
  }
  public unary(i: number): UnaryContext {
    return this.getTypedRuleContext(UnaryContext, i) as UnaryContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_multiplicative;
  }
}

export class UnaryContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public unary(): UnaryContext {
    return this.getTypedRuleContext(UnaryContext, 0) as UnaryContext;
  }
  public postfix(): PostfixContext {
    return this.getTypedRuleContext(PostfixContext, 0) as PostfixContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_unary;
  }
}

export class PostfixContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public primary(): PrimaryContext {
    return this.getTypedRuleContext(PrimaryContext, 0) as PrimaryContext;
  }
  public Identifier_list(): TerminalNode[] {
    return this.getTokens(TemplateXExpressionParser.Identifier);
  }
  public Identifier(i: number): TerminalNode {
    return this.getToken(TemplateXExpressionParser.Identifier, i);
  }
  public expression_list(): ExpressionContext[] {
    return this.getTypedRuleContexts(ExpressionContext) as ExpressionContext[];
  }
  public expression(i: number): ExpressionContext {
    return this.getTypedRuleContext(ExpressionContext, i) as ExpressionContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_postfix;
  }
}

export class PrimaryContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public Number(): TerminalNode {
    return this.getToken(TemplateXExpressionParser.Number, 0);
  }
  public String(): TerminalNode {
    return this.getToken(TemplateXExpressionParser.String, 0);
  }
  public Identifier(): TerminalNode {
    return this.getToken(TemplateXExpressionParser.Identifier, 0);
  }
  public arguments(): ArgumentsContext {
    return this.getTypedRuleContext(ArgumentsContext, 0) as ArgumentsContext;
  }
  public expression(): ExpressionContext {
    return this.getTypedRuleContext(ExpressionContext, 0) as ExpressionContext;
  }
  public members(): MembersContext {
    return this.getTypedRuleContext(MembersContext, 0) as MembersContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_primary;
  }
}

export class ArgumentsContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public expression_list(): ExpressionContext[] {
    return this.getTypedRuleContexts(ExpressionContext) as ExpressionContext[];
  }
  public expression(i: number): ExpressionContext {
    return this.getTypedRuleContext(ExpressionContext, i) as ExpressionContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_arguments;
  }
}

export class MembersContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public member_list(): MemberContext[] {
    return this.getTypedRuleContexts(MemberContext) as MemberContext[];
  }
  public member(i: number): MemberContext {
    return this.getTypedRuleContext(MemberContext, i) as MemberContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_members;
  }
}

export class MemberContext extends ParserRuleContext {
  constructor(parser?: TemplateXExpressionParser, parent?: ParserRuleContext, invokingState?: number) {
    super(parent, invokingState);
    this.parser = parser;
  }
  public String(): TerminalNode {
    return this.getToken(TemplateXExpressionParser.String, 0);
  }
  public expression(): ExpressionContext {
    return this.getTypedRuleContext(ExpressionContext, 0) as ExpressionContext;
  }
  public get ruleIndex(): number {
    return TemplateXExpressionParser.RULE_member;
  }
}
