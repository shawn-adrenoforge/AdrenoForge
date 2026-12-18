/**
 * AdrenoForge Strict TypeScript-Subset -> --!strict Luau Transpiler (v0.1)
 *
 * Enforces sandbox safety & strict typing so LLM-generated gameplay scripts
 * compile deterministically to fast ARM64 Luau bytecode.
 */

const FORBIDDEN_PATTERNS = [
  { regex: /\beval\s*\(/, reason: "eval() is forbidden in AdrenoForge sandbox" },
  { regex: /\bnew\s+Function\b/, reason: "Dynamic Function construction is forbidden" },
  { regex: /:\s*any\b/, reason: "Implicit/explicit 'any' type is forbidden; use strict types from engine.d.ts" },
  { regex: /\bprocess\./, reason: "Node process APIs are unavailable on handheld sandbox" },
  { regex: /\brequire\s*\(/, reason: "Dynamic require() is forbidden; use engine globals" }
];

function mapType(tsType) {
  const t = tsType.trim();
  if (t === "void") return "()";
  if (t === "number" || t === "string" || t === "boolean") return t;
  if (t.endsWith(" | undefined")) {
    return `${mapType(t.slice(0, -12))}?`;
  }
  if (t.endsWith("[]")) {
    return `{ ${mapType(t.slice(0, -2))} }`;
  }
  return t;
}

function convertExpr(expr) {
  let out = expr.trim();
  if (out.endsWith(";")) out = out.slice(0, -1).trim();

  // Replace null/undefined with nil
  out = out.replace(/\b(null|undefined)\b/g, "nil");

  // Strict equality / inequality & boolean logic
  out = out.replace(/===/g, "==").replace(/!==/g, "~=").replace(/!=/g, "~=");
  out = out.replace(/&&/g, " and ").replace(/\|\|/g, " or ");

  // Unary logical not: !foo -> not foo (avoiding ~=)
  out = out.replace(/(^|[\s(])!(?!=)/g, "$1not ");

  // Math.* -> math.*
  out = out.replace(/\bMath\./g, "math.");

  // Simple object literals `{ key: value, ... }` -> `{ key = value, ... }`
  out = out.replace(/\{([^{}]+)\}/g, (match, inner) => {
    if (!inner.includes(":")) return match;
    const converted = inner.replace(/(\b[A-Za-z_]\w*)\s*:/g, "$1 =");
    return `{${converted}}`;
  });

  // Prefix/postfix increment inside standalone statements handled separately
  return out;
}

function convertParams(paramsStr) {
  if (!paramsStr.trim()) return "";
  return paramsStr
    .split(",")
    .map((p) => {
      const m = p.trim().match(/^([A-Za-z_]\w*)\s*:\s*(.+)$/);
      if (!m) return p.trim();
      return `${m[1]}: ${mapType(m[2])}`;
    })
    .join(", ");
}

/**
 * Transpiles a strict TypeScript gameplay script to --!strict Luau.
 * @param {string} tsSource
 * @param {string} [filename]
 * @returns {{ ok: boolean, luau: string, exports: string[], errors: string[] }}
 */
export function transpileTsToLuau(tsSource, filename = "main.ts") {
  const errors = [];
  const exports = [];
  const rawLines = tsSource.replace(/\r\n/g, "\n").split("\n");

  for (let i = 0; i < rawLines.length; i++) {
    const line = rawLines[i];
    for (const rule of FORBIDDEN_PATTERNS) {
      if (rule.regex.test(line)) {
        errors.push(`${filename}:${i + 1}: ${rule.reason}`);
      }
    }
  }

  if (errors.length > 0) {
    return { ok: false, luau: "", exports: [], errors };
  }

  const out = [
    "--!strict",
    `-- Auto-compiled by AdrenoForge ts2luau from ${filename}`,
    "-- Target: Qualcomm Adreno 740 ARM64 Luau Sandbox",
    ""
  ];

  const blockStack = [];
  let inInterface = false;

  for (let i = 0; i < rawLines.length; i++) {
    const raw = rawLines[i];
    const trimmed = raw.trim();
    const indent = "  ".repeat(blockStack.length);

    if (trimmed === "") {
      out.push("");
      continue;
    }

    // Comments
    if (trimmed.startsWith("//")) {
      out.push(`${indent}--${trimmed.slice(2)}`);
      continue;
    }

    // Strip TS type imports
    if (trimmed.startsWith("import ")) {
      continue;
    }

    // Interface start
    const ifaceMatch = trimmed.match(/^(export\s+)?interface\s+([A-Za-z_]\w*)\s*\{$/);
    if (ifaceMatch) {
      inInterface = true;
      const prefix = ifaceMatch[1] ? "export type" : "type";
      out.push(`${indent}${prefix} ${ifaceMatch[2]} = {`);
      blockStack.push("interface");
      continue;
    }

    if (inInterface) {
      if (trimmed === "}") {
        blockStack.pop();
        inInterface = false;
        out.push(`${"  ".repeat(blockStack.length)}}`);
        continue;
      }
      const fieldMatch = trimmed.match(/^([A-Za-z_]\w*)\s*:\s*([^;]+);?$/);
      if (fieldMatch) {
        out.push(`${indent}${fieldMatch[1]}: ${mapType(fieldMatch[2])},`);
        continue;
      }
      errors.push(`${filename}:${i + 1}: Unsupported interface member: ${trimmed}`);
      continue;
    }

    // Closing brace with else / else if
    const elseIfMatch = trimmed.match(/^\}\s*else\s+if\s*\((.+)\)\s*\{$/);
    if (elseIfMatch) {
      const parentIndent = "  ".repeat(Math.max(0, blockStack.length - 1));
      out.push(`${parentIndent}elseif ${convertExpr(elseIfMatch[1])} then`);
      continue;
    }

    if (/^\}\s*else\s*\{$/.test(trimmed)) {
      const parentIndent = "  ".repeat(Math.max(0, blockStack.length - 1));
      out.push(`${parentIndent}else`);
      continue;
    }

    // Plain closing brace
    if (trimmed === "}") {
      if (blockStack.length === 0) {
        errors.push(`${filename}:${i + 1}: Unexpected closing brace '}'`);
        continue;
      }
      blockStack.pop();
      out.push(`${"  ".repeat(blockStack.length)}end`);
      continue;
    }

    // Function declaration
    const fnMatch = trimmed.match(
      /^(export\s+)?function\s+([A-Za-z_]\w*)\s*\(([^)]*)\)\s*(?::\s*([^{]+))?\s*\{$/
    );
    if (fnMatch) {
      const isExport = Boolean(fnMatch[1]);
      const fnName = fnMatch[2];
      const params = convertParams(fnMatch[3]);
      const ret = fnMatch[4] ? `: ${mapType(fnMatch[4])}` : "";
      if (isExport) exports.push(fnName);
      out.push(`${indent}local function ${fnName}(${params})${ret}`);
      blockStack.push("function");
      continue;
    }

    // If statement
    const ifMatch = trimmed.match(/^if\s*\((.+)\)\s*\{$/);
    if (ifMatch) {
      out.push(`${indent}if ${convertExpr(ifMatch[1])} then`);
      blockStack.push("if");
      continue;
    }

    // While loop
    const whileMatch = trimmed.match(/^while\s*\((.+)\)\s*\{$/);
    if (whileMatch) {
      out.push(`${indent}while ${convertExpr(whileMatch[1])} do`);
      blockStack.push("while");
      continue;
    }

    // Numeric for loop: for (let i = 0; i < N; i++) {
    const forMatch = trimmed.match(
      /^for\s*\(\s*let\s+([A-Za-z_]\w*)(?:\s*:\s*number)?\s*=\s*([^;]+);\s*\1\s*<\s*([^;]+);\s*\1\+\+\s*\)\s*\{$/
    );
    if (forMatch) {
      out.push(`${indent}for ${forMatch[1]} = ${convertExpr(forMatch[2])}, (${convertExpr(forMatch[3])}) - 1 do`);
      blockStack.push("for");
      continue;
    }

    // Variable declaration: const/let name: Type = expr;
    const varMatch = trimmed.match(/^(?:const|let)\s+([A-Za-z_]\w*)(?:\s*:\s*([^=]+))?\s*=\s*(.+);?$/);
    if (varMatch) {
      const varName = varMatch[1];
      const typeAnn = varMatch[2] ? `: ${mapType(varMatch[2])}` : "";
      const val = convertExpr(varMatch[3]);
      out.push(`${indent}local ${varName}${typeAnn} = ${val}`);
      continue;
    }

    // Return statement
    if (trimmed === "return;" || trimmed === "return") {
      out.push(`${indent}return`);
      continue;
    }
    const retMatch = trimmed.match(/^return\s+(.+);?$/);
    if (retMatch) {
      out.push(`${indent}return ${convertExpr(retMatch[1])}`);
      continue;
    }

    // Increment / decrement statements
    const incMatch = trimmed.match(/^([A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)\+\+;?$/);
    if (incMatch) {
      out.push(`${indent}${incMatch[1]} += 1`);
      continue;
    }
    const decMatch = trimmed.match(/^([A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)--;?$/);
    if (decMatch) {
      out.push(`${indent}${decMatch[1]} -= 1`);
      continue;
    }

    // Assignment or function call statement
    out.push(`${indent}${convertExpr(trimmed)}`);
  }

  if (blockStack.length !== 0) {
    errors.push(`${filename}: Unclosed blocks remaining (${blockStack.join(", ")})`);
  }

  if (exports.length > 0) {
    out.push("");
    out.push("return {");
    for (const exp of exports) {
      out.push(`  ${exp} = ${exp},`);
    }
    out.push("}");
  }

  return {
    ok: errors.length === 0,
    luau: out.join("\n") + "\n",
    exports,
    errors
  };
}
