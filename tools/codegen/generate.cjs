const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const crypto = require('node:crypto');
const { execFileSync } = require('node:child_process');
const ts = require('typescript');
const { CodeGenerator, RenderingLanguage } = require('ts-gyb');

const root = path.resolve(__dirname, '../..');
const check = process.argv.includes('--check');
const predefined = {
  Float64: ['CGFloat', 'Double'],
  Int32: ['Int', 'Int'],
  RichSpans: ['[RichSpan]', 'List<RichSpan>'],
  InputArray: ['Never', 'Nothing'],
  CornerRadius: ['CornerRadius', 'CornerRadius'],
  CornerRadii: ['[CornerRadius]', 'List<CornerRadius>'],
  EdgeNumbers: ['[CGFloat]', 'List<Double>'],
  EdgeStrings: ['[String]', 'List<String>'],
  ShadowLayers: ['[ShadowLayer]', 'List<ShadowLayer>'],
};
const kinds = {
  Float64: 'number',
  Int32: 'integer',
  RichSpans: 'richSpans',
  InputArray: 'array',
  CornerRadius: 'cornerRadius',
  CornerRadii: 'cornerRadii',
  EdgeNumbers: 'edgeNumbers',
  EdgeStrings: 'edgeStrings',
  ShadowLayers: 'shadowLayers',
};
const files = (directory) =>
  fs
    .readdirSync(directory)
    .sort()
    .filter((name) => name.endsWith('.ts'))
    .map((name) => path.join(directory, name));
const commonFiles = files(path.join(root, 'catalog/shared'));
const componentFiles = files(path.join(root, 'catalog/components'));
const config = path.join(root, 'catalog/tsconfig.json');
const program = ts.createProgram([...commonFiles, ...componentFiles], {
  strict: true,
  noEmit: true,
  skipLibCheck: true,
});
const diagnostics = ts.getPreEmitDiagnostics(program);
if (diagnostics.length)
  throw Error(
    ts.formatDiagnosticsWithColorAndContext(diagnostics, {
      getCurrentDirectory: () => root,
      getCanonicalFileName: (f) => f,
      getNewLine: () => '\n',
    }),
  );
// Type aliases of string-literal unions in shared/types.ts are closed vocabularies.
// They project to native enums whose raw values remain the JSON wire names.
const enums = {};
for (const node of program.getSourceFile(path.join(root, 'catalog/shared/types.ts')).statements) {
  if (!ts.isTypeAliasDeclaration(node) || !ts.isUnionTypeNode(node.type)) continue;
  const values = node.type.types.map((member) =>
    ts.isLiteralTypeNode(member) && ts.isStringLiteral(member.literal) ? member.literal.text : null,
  );
  if (values.includes(null)) continue;
  if (new Set(values).size !== values.length || values.some((value) => !/^[a-z][A-Za-z0-9]*$/.test(value)))
    throw Error(`Enum wire names must be unique lowerCamelCase identifiers: ${node.name.text}`);
  enums[node.name.text] = values;
  predefined[node.name.text] = [node.name.text, node.name.text];
  kinds[node.name.text] = `enum:${node.name.text}`;
}
const swiftKeywords = new Set(['default', 'case', 'class', 'enum', 'in', 'is', 'repeat', 'return', 'self', 'switch']);
const kotlinCase = (value) => value.replace(/([a-z0-9])([A-Z])/g, '$1_$2').toUpperCase();
function swiftEnums() {
  return Object.entries(enums)
    .map(([name, values]) => {
      const cases = values.map((value) => `    case ${swiftKeywords.has(value) ? `\`${value}\`` : value}`);
      return [`enum ${name}: String, CaseIterable {`, ...cases, '}', ''].join('\n');
    })
    .join('\n');
}
function kotlinEnums() {
  return Object.entries(enums)
    .map(([name, values]) =>
      [
        `enum class ${name}(val wireName: String) {`,
        ...values.map((value) => `    ${kotlinCase(value)}("${value}"),`),
        '    ;',
        '',
        '    companion object {',
        `        fun fromWireName(name: String?): ${name}? = values().firstOrNull { it.wireName == name }`,
        '    }',
        '}',
        '',
      ].join('\n'),
    )
    .join('\n');
}
// Contracts are declarations, never executable configuration or behavior.
for (const file of [...commonFiles, ...componentFiles]) {
  for (const node of program.getSourceFile(file).statements) {
    if (
      ![
        ts.isImportDeclaration,
        ts.isExportDeclaration,
        ts.isInterfaceDeclaration,
        ts.isTypeAliasDeclaration,
        ts.isEnumDeclaration,
      ].some((test) => test(node))
    )
      throw Error(`Only type declarations are supported: ${file}`);
    if (ts.isInterfaceDeclaration(node) && node.members.some((member) => !ts.isPropertySignature(member)))
      throw Error(`Component type contracts cannot contain methods: ${node.name.text}`);
    if (ts.isInterfaceDeclaration(node)) {
      for (const clause of node.heritageClauses ?? []) {
        for (const base of clause.types) {
          if (!ts.isIdentifier(base.expression) || base.typeArguments?.length)
            throw Error(`Use imported property interfaces, not utility/generic inheritance: ${node.name.text}`);
        }
      }
      if (node.name.text.startsWith('Generated') && node.members.length)
        throw Error(`Compose shared property interfaces for renderer contracts: ${node.name.text}`);
    }
  }
}
const generator = new CodeGenerator(new Set(Object.keys(predefined)), {}, false, false);
const shared = generator.parseTarget(commonFiles, undefined, config);
const target = generator.parseTarget(componentFiles, undefined, config);
function kind(type) {
  if (type.kind === 'optionalType') {
    const inner = kind(type.wrappedType);
    if (inner === 'number') return 'optionalNumber';
    if (inner === 'string') return 'optionalString';
    if (['richSpans', 'cornerRadius', 'cornerRadii', 'edgeNumbers', 'edgeStrings', 'shadowLayers'].includes(inner))
      return inner;
    throw Error(`Unsupported nullable projection: ${inner}`);
  }
  if (type.kind === 'predefinedType' && kinds[type.name]) return kinds[type.name];
  if (type.kind === 'basicType') return type.value;
  throw Error(`Unsupported projection: ${JSON.stringify(type)}`);
}
const groups = {};
const groupNames = {};
for (const module of shared.modules) {
  const name = module.name;
  const domain = name.endsWith('Props') ? 'props' : name.endsWith('Style') ? 'style' : null;
  if (!domain) throw Error(`Shared interface must end with Props or Style: ${name}`);
  const base = name.replace(/(Props|Style)$/, '');
  const group = base[0].toLowerCase() + base.slice(1);
  groupNames[name] = group;
  groups[group] ??= {};
  groups[group][domain] = Object.fromEntries(module.members.map((field) => [field.name, { type: kind(field.type) }]));
}
const components = {};
for (const module of target.modules.filter((m) => m.name.startsWith('Generated'))) {
  const name = module.name.replace(/^Generated/, '').replace(/Properties$/, '');
  components[name] = {
    groups: module.exportedInterfaceBases.map((base) => {
      if (!groupNames[base]) throw Error(`Unknown shared contract: ${base}`);
      return groupNames[base];
    }),
  };
}
const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'templatex-types-'));
try {
  const outputs = {};
  for (const [language, suffix, index, output] of [
    [RenderingLanguage.Swift, 'swift', 0, 'platform/ios/generated/GeneratedComponentTypes.swift'],
    [
      RenderingLanguage.Kotlin,
      'kt',
      1,
      'platform/android/library/src/main/java/com/templatex/android/generated/GeneratedComponentTypes.kt',
    ],
  ]) {
    const file = path.join(temp, `types.${suffix}`);
    generator.renderModules(target.modules, {
      language,
      outputPath: file,
      templatePath: path.join(__dirname, suffix === 'swift' ? 'swift.mustache' : 'kotlin.mustache'),
      typeNameMap: Object.fromEntries(Object.entries(predefined).map(([name, values]) => [name, values[index]])),
    });
    const declarations = suffix === 'swift' ? swiftEnums() : kotlinEnums();
    if (declarations) fs.appendFileSync(file, `\n${declarations}`);
    if (suffix === 'swift')
      execFileSync('xcrun', [
        'swift-format',
        'format',
        '--in-place',
        '--configuration',
        path.join(root, '.swift-format'),
        file,
      ]);
    outputs[output] = fs.readFileSync(file, 'utf8');
  }
  const inputFiles = [
    ...commonFiles,
    ...componentFiles,
    config,
    ...['generate.cjs', 'swift.mustache', 'kotlin.mustache', 'package.json', 'package-lock.json'].map((f) =>
      path.join(__dirname, f),
    ),
  ];
  const sha = (value) => crypto.createHash('sha256').update(value).digest('hex');
  const model = {
    version: 1,
    components,
    groups,
    enums,
    componentFieldOrder: Object.fromEntries(
      target.modules
        .filter((m) => m.name.startsWith('Generated'))
        .map((m) => [
          m.name.replace(/^Generated/, '').replace(/Properties$/, ''),
          m.members.map((field) => field.name),
        ]),
    ),
    inputs: Object.fromEntries(inputFiles.sort().map((f) => [path.relative(root, f), sha(fs.readFileSync(f))])),
    nativeOutputs: Object.fromEntries(Object.entries(outputs).map(([file, content]) => [file, sha(content)])),
  };
  outputs['catalog/generated-type-model.json'] = JSON.stringify(model, null, 2) + '\n';
  for (const [file, content] of Object.entries(outputs)) {
    const dest = path.join(root, file);
    if (check) {
      if (!fs.existsSync(dest) || fs.readFileSync(dest, 'utf8') !== content)
        throw Error(`Stale generated type file: ${file}`);
    } else fs.writeFileSync(dest, content);
  }
} finally {
  fs.rmSync(temp, { recursive: true, force: true });
}
