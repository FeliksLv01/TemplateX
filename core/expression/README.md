# Expression engine

This standalone C++ expression library has no dependency on the template runtime, Yoga, renderers, or platform objects. ANTLR4 4.13.2 handles only lexical and syntactic parsing; TemplateX owns the AST, type checking, value semantics, dependency reads, and execution budgets.

## Build and use

Run from the TemplateX root (Java 17 is required only at build time):

```sh
python3 tools/sync_deps.py
cmake --preset host
cmake --build --preset host --target templatex_expression_static expression_test
ctest --preset host -R '^expression_test$'
```

`JAVA_HOME` may select the Java installation. The static library is `out/cmake/host/lib/libTemplateXExpression.a`. Installed consumers link `TemplateX::Expression`, a self-contained archive including the private ANTLR runtime.

```cpp
std::shared_ptr<const templatex::CompiledExpression> expression;
auto status = templatex::CompiledExpression::Compile(
    "server.price * form.quantity", &expression);
if (!status.ok()) { /* Display the compile error. */ }
else {
  templatex::ExpressionResult result;
  status = expression->Evaluate(context, &result);
  if (status.ok()) { /* Consume result.value and result.reads. */ }
}
```

`context` is a `Value::Object` with explicitly supplied scopes such as server, form, host, and item. There are no implicit globals. The AST is independent of the ANTLR parse tree and can be evaluated repeatedly against new state; the expression library does not cache per-instance results.

## Implemented semantics

- Arithmetic, numeric comparisons, structural equality, unary operators, strict-boolean short-circuit logic, ternary expressions, and `??`.
- JSON values, Unicode strings, array/object literals, member access, and dynamic indexing. Objects expose only their own keys.
- Missing is distinct from null. A missing field or out-of-bounds array access yields internal Missing, which `??` may replace. Returning Missing or reading it in an ordinary operation is an error. Ordinary access through Missing/null also fails; optional-access rules are below.
- No implicit coercion. `+` only adds numbers; use `concat` for strings. Numbers must be finite binary64 values, and integer absolute values, including operation results, must not exceed 2^53−1.
- Allowlisted pure functions: `len`, `concat`, `min`, `max`, and `abs`. `len` counts Unicode scalar values, not bytes or visible grapheme clusters. Function names and arity are checked at compile time.
- Static type inference from literals, operators, and function signatures rejects provable type errors even in unreachable branches. Unknown data-path types are checked at evaluation time; runtime errors such as division by zero are not executed during compilation.
- Syntax, Unicode, type, missing-value, arithmetic, and budget errors are returned as Status values with categories and locations. Internal ANTLR/evaluator exceptions are caught at public API boundaries and are not thrown into the host. Callers add node/property context.

## Dependencies and budgets

### Optional chaining

`value?.field` and `value?.[index]` are supported; `fn?.()` and object-method calls are not:

```js
form.user?.name ?? 'Not provided'
server.items?.[form.selected]?.title ?? 'Unavailable'
```

If the receiver is null or Missing, that optional access and the remainder of the same continuous chain short-circuit to Missing. The index and later members are not evaluated. Only an empty receiver short-circuits: if a present receiver lacks a property, a subsequent ordinary access still fails unless another `?.` is used.

```js
null?.user.name ?? 'none'              // The continuous chain short-circuits.
(null?.user).name                     // MissingError: parentheses end the chain.
({'user': null})?.user.name           // TypeError: user is null and the next access is ordinary.
({'user': null})?.user?.name ?? 'none' // 'none'
```

The AST has explicit Chain boundaries so short-circuit state cannot cross parentheses, conditionals, or function arguments. When a receiver becomes present again, evaluation re-reads the index and later fields and replaces the dependency set. Compile-time checks still examine provable type errors and invalid functions throughout the expression; optional chaining does not hide them.

This is not full JavaScript: Missing is not serialized as undefined; outputting `missing?.field` alone still produces MissingError unless `??` provides a fallback. Numbers, booleans, and strings are not boxed for property access. `0`, `false`, and empty strings are not nullish receivers.

### Read tracking and limits

`reads` is the set of JSON Pointers actually read during the current evaluation, including ancestors. Short-circuited branches are not subscribed. Dynamic indexing records reads of the index expression, container, and concrete item. On failure, reads already made are retained to support recovery when data appears. Each evaluation rebuilds the set instead of reusing dependencies from a previous branch. Ancestor subscriptions are conservative and may cause extra updates; this is not yet a minimal dependency graph.

Default limits: 8,192 source bytes, 512 tokens including EOF, 512 AST nodes, depth 64, 10,000 execution steps, 10,000 cumulative value nodes, and 65,536 cumulative string bytes. The value budget covers input validation and intermediate results, not only final output; structural comparisons also consume steps. Source/token/parenthesis-depth checks run before compilation, followed by an AST check for left-associative-chain depth. Compilation limits may only be tightened; trusted hosts may configure other budgets.

The native template assembler keeps the validation cost of its most recently scanned immutable `data` object. Bindings over the same snapshot reuse the node and string-byte counts. Every evaluation still charges those counts to its own budget. A new snapshot, a tighter depth limit, or insufficient remaining budget triggers the original traversal, preserving the first validation error. Item, index, props, theme, and event inputs are checked for each evaluation.

## WASM verification

With the Emscripten SDK active, run the same C++ tests:

```sh
emcmake cmake -S . -B out/cmake/expression-test-web -G Ninja
cmake --build out/cmake/expression-test-web --target expression_test
ctest --test-dir out/cmake/expression-test-web --output-on-failure
```

The expression and ANTLR modules enable exceptions/RTTI locally without changing other core modules' defaults. Final WASM linking requires `-fexceptions`; tests use a 4 MiB stack. Do not treat unmeasured binary size or performance as a production result.

For browser playgrounds, TemplateX owns the JSON bridge and WebAssembly build. Export the self-contained runtime artifacts to a consumer project with:

```sh
python3 tools/build_expression_wasm.py --output out/expression-wasm
```

Consumer repositories should commit or package the generated JavaScript and WebAssembly artifacts, not copy the C++ bridge or link TemplateX intermediate object files themselves.

## Not yet implemented

Full schema-driven static type checking, user-defined pure-function registration, cache version keys, static dependency analysis, cycle detection for business-derived values, and structured error objects. The template runtime uses the expression engine for property bindings and click-time event parameters; this does not make the remaining capabilities complete.

The runtime grammar is `HiExpression.g4` in this directory, initially copied from workspace `docs/contracts/HiExpression.g4`. CMake writes generated files under its build directory; generated parser sources are not committed. Future language changes should update the design appendix and tests rather than maintain two evaluators.
## Runtime size note

The ANTLR4 runtime is patched during dependency sync and demo packaging to remove the unused parse-tree pattern/XPath API. The grammar-generated lexer/parser and on-device expression compilation remain available on iOS, Android, and WASM. See [the dependency patch](../../third_party/antlr4/README.md).
