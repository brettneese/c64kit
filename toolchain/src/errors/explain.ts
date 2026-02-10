export interface ErrorExplanation {
  pattern: RegExp;
  code: string;
  explanation: string;
  suggestion: string;
}

const KNOWN_ERRORS: ErrorExplanation[] = [
  {
    pattern: /Memory overlap:/i,
    code: "memory_overlap",
    explanation: "Configured memory regions overlap in memory.toml.",
    suggestion: "Move code/screen/charset/sprite regions so start/end addresses do not intersect.",
  },
  {
    pattern: /VIC bank violation:/i,
    code: "vic_bank_violation",
    explanation: "A VIC-related memory region is outside the selected 16KB bank.",
    suggestion: "Ensure screen/charset/sprite addresses all reside inside vic.bank range.",
  },
  {
    pattern: /must be 64-byte aligned/i,
    code: "sprite_alignment",
    explanation: "Sprite data address is not aligned to 64-byte boundary.",
    suggestion: "Use address divisible by 64 and C64KIT_SPRITE_ALIGNED for static buffers.",
  },
  {
    pattern: /undefined reference|undeclared/i,
    code: "symbol_missing",
    explanation: "A function or symbol is missing during compile/link.",
    suggestion: "Check header includes and function spelling; verify source file is included in build.",
  },
  {
    pattern: /error: expected/i,
    code: "c_syntax",
    explanation: "C parser reported a syntax issue.",
    suggestion: "Review punctuation and braces near the reported line.",
  },
];

export function explainCompilerError(stderr: string): string[] {
  const explanations: string[] = [];

  for (const err of KNOWN_ERRORS) {
    if (err.pattern.test(stderr)) {
      explanations.push(`[${err.code}] ${err.explanation} Fix: ${err.suggestion}`);
    }
  }

  if (explanations.length === 0 && stderr.trim().length > 0) {
    explanations.push("No specific mapping found. Inspect the first compiler error and fix that line first.");
  }

  return explanations;
}
