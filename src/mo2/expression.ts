import type { Mo2Object, Mo2Value } from './types';

type TokenType =
  | 'number'
  | 'string'
  | 'ident'
  | 'dollar'
  | 'op'
  | 'lparen'
  | 'rparen'
  | 'lbracket'
  | 'rbracket'
  | 'comma'
  | 'eof';

interface Token {
  type: TokenType;
  value: string;
}

function tokenize(source: string): Token[] {
  const tokens: Token[] = [];
  let i = 0;

  while (i < source.length) {
    const ch = source[i];
    if (/\s/.test(ch)) {
      i++;
      continue;
    }
    if (ch === "'") {
      throw new Error('guillemets simples interdits. Utilise des guillemets doubles.');
    }
    if (ch === '"') {
      let str = '';
      i++;
      let closed = false;
      while (i < source.length) {
        const c = source[i];
        if (c === '\\' && i + 1 < source.length) {
          const next = source[i + 1];
          if (next === 'n') str += '\n';
          else if (next === 't') str += '\t';
          else str += next;
          i += 2;
          continue;
        }
        if (c === '"') {
          closed = true;
          i++;
          break;
        }
        str += c;
        i++;
      }
      if (!closed) throw new Error('guillemets doubles non fermes');
      tokens.push({ type: 'string', value: str });
      continue;
    }
    if (ch === '$') {
      const m = /^\$([A-Za-z_][A-Za-z0-9_]*)/.exec(source.slice(i));
      if (!m) throw new Error("le signe $ doit etre suivi d'un nom de variable");
      tokens.push({ type: 'dollar', value: m[1] });
      i += m[0].length;
      continue;
    }
    if (/[0-9]/.test(ch) || (ch === '.' && /[0-9]/.test(source[i + 1] ?? ''))) {
      const m = /^(?:\d+\.\d*|\d*\.\d+|\d+)/.exec(source.slice(i));
      if (m) {
        tokens.push({ type: 'number', value: m[0] });
        i += m[0].length;
        continue;
      }
    }
    if (/[A-Za-z_]/.test(ch)) {
      const m = /^[A-Za-z_][A-Za-z0-9_]*/.exec(source.slice(i));
      if (m) {
        tokens.push({ type: 'ident', value: m[0] });
        i += m[0].length;
        continue;
      }
    }

    const two = source.slice(i, i + 2);
    if (['==', '!=', '>=', '<=', '&&', '||'].includes(two)) {
      tokens.push({ type: 'op', value: two });
      i += 2;
      continue;
    }
    if ('+-*/%><!'.includes(ch)) {
      tokens.push({ type: 'op', value: ch });
      i++;
      continue;
    }
    if (ch === '(') {
      tokens.push({ type: 'lparen', value: ch });
      i++;
      continue;
    }
    if (ch === ')') {
      tokens.push({ type: 'rparen', value: ch });
      i++;
      continue;
    }
    if (ch === '[') {
      tokens.push({ type: 'lbracket', value: ch });
      i++;
      continue;
    }
    if (ch === ']') {
      tokens.push({ type: 'rbracket', value: ch });
      i++;
      continue;
    }
    if (ch === ',') {
      tokens.push({ type: 'comma', value: ch });
      i++;
      continue;
    }
    throw new Error(`caractere invalide dans l'expression : ${ch}`);
  }

  tokens.push({ type: 'eof', value: '' });
  return tokens;
}

export function mo2ValueToString(val: Mo2Value): string {
  if (typeof val === 'boolean') return val ? 'true' : 'false';
  if (typeof val === 'number') return String(val);
  if (typeof val === 'string') return val;
  throw new Error('type de valeur interdit dans une addition de texte');
}

function rectsOverlap(a: Mo2Object, b: Mo2Object): boolean {
  const ax = Number(a.px || 0);
  const ay = Number(a.py || 0);
  const aw = Math.max(1, Number(a.x || 1));
  const ah = Math.max(1, Number(a.y || 1));
  const bx = Number(b.px || 0);
  const by = Number(b.py || 0);
  const bw = Math.max(1, Number(b.x || 1));
  const bh = Math.max(1, Number(b.y || 1));
  return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

class ExprParser {
  private pos = 0;
  constructor(
    private tokens: Token[],
    private memory: Record<string, Mo2Value>,
    private objects: Mo2Object[] | null
  ) {}

  private peek(): Token {
    return this.tokens[this.pos] ?? { type: 'eof', value: '' };
  }

  private consume(): Token {
    return this.tokens[this.pos++] ?? { type: 'eof', value: '' };
  }

  private expect(type: TokenType, msg: string): Token {
    const tok = this.consume();
    if (tok.type !== type) throw new Error(msg);
    return tok;
  }

  parseFull(allowBooleanOps: boolean): Mo2Value {
    const val = allowBooleanOps ? this.parseOr() : this.parseAdd();
    if (this.peek().type !== 'eof') {
      throw new Error('expression invalide');
    }
    return val;
  }

  private parseOr(): Mo2Value {
    let left = this.parseAnd();
    while (
      (this.peek().type === 'op' && this.peek().value === '||') ||
      (this.peek().type === 'ident' && this.peek().value === 'or')
    ) {
      this.consume();
      const right = this.parseAnd();
      left = Boolean(left) || Boolean(right);
    }
    return left;
  }

  private parseAnd(): Mo2Value {
    let left = this.parseNot();
    while (
      (this.peek().type === 'op' && this.peek().value === '&&') ||
      (this.peek().type === 'ident' && this.peek().value === 'and')
    ) {
      this.consume();
      const right = this.parseNot();
      left = Boolean(left) && Boolean(right);
    }
    return left;
  }

  private parseNot(): Mo2Value {
    if (
      (this.peek().type === 'op' && this.peek().value === '!') ||
      (this.peek().type === 'ident' && this.peek().value === 'not')
    ) {
      this.consume();
      return !Boolean(this.parseNot());
    }
    return this.parseCompare();
  }

  private parseCompare(): Mo2Value {
    const left = this.parseAdd();
    const tok = this.peek();
    if (tok.type === 'op' && ['==', '!=', '>', '>=', '<', '<='].includes(tok.value)) {
      let current = left;
      let ok = true;
      while (this.peek().type === 'op' && ['==', '!=', '>', '>=', '<', '<='].includes(this.peek().value)) {
        const op = this.consume().value;
        const right = this.parseAdd();
        if (ok) {
          if (op === '==') ok = current === right;
          else if (op === '!=') ok = current !== right;
          else if (op === '>') ok = Number(current) > Number(right);
          else if (op === '>=') ok = Number(current) >= Number(right);
          else if (op === '<') ok = Number(current) < Number(right);
          else if (op === '<=') ok = Number(current) <= Number(right);
        }
        current = right;
      }
      return ok;
    }
    return left;
  }

  private parseAdd(): Mo2Value {
    let left = this.parseMul();
    while (this.peek().type === 'op' && (this.peek().value === '+' || this.peek().value === '-')) {
      const op = this.consume().value;
      const right = this.parseMul();
      if (op === '+') {
        if (Array.isArray(left) && Array.isArray(right)) {
          left = [...left, ...right];
        } else if (typeof left === 'string' || typeof right === 'string') {
          left = mo2ValueToString(left) + mo2ValueToString(right);
        } else if (typeof left !== 'number' || typeof right !== 'number') {
          throw new Error("l'addition numerique exige deux nombres");
        } else {
          left = left + right;
        }
      } else {
        if (typeof left === 'string' || typeof right === 'string') {
          throw new Error('on peut seulement additionner du texte avec +, pas -, *, / ou %.');
        }
        if (typeof left !== 'number' || typeof right !== 'number') {
          throw new Error('les operations -, *, / et % exigent deux nombres');
        }
        left = left - right;
      }
    }
    return left;
  }

  private parseMul(): Mo2Value {
    let left = this.parseUnary();
    while (
      this.peek().type === 'op' &&
      (this.peek().value === '*' || this.peek().value === '/' || this.peek().value === '%')
    ) {
      const op = this.consume().value;
      const right = this.parseUnary();
      if (typeof left === 'string' || typeof right === 'string') {
        throw new Error('on peut seulement additionner du texte avec +, pas -, *, / ou %.');
      }
      if (typeof left !== 'number' || typeof right !== 'number') {
        throw new Error('les operations -, *, / et % exigent deux nombres');
      }
      if (op === '*') left = left * right;
      else if (op === '/') {
        if (right === 0) throw new Error('division par zero interdite');
        left = left / right;
      } else {
        if (right === 0) throw new Error('modulo par zero interdit');
        left = left % right;
      }
    }
    return left;
  }

  private parseUnary(): Mo2Value {
    if (this.peek().type === 'op' && (this.peek().value === '+' || this.peek().value === '-')) {
      const op = this.consume().value;
      const val = this.parseUnary();
      if (typeof val !== 'number') {
        throw new Error('un signe + ou - devant une valeur exige un nombre');
      }
      return op === '-' ? -val : +val;
    }
    return this.parsePostfix();
  }

  private parsePostfix(): Mo2Value {
    let val = this.parsePrimary();
    while (this.peek().type === 'lbracket') {
      this.consume();
      const idx = this.parseAdd();
      this.expect('rbracket', 'crochet ] manquant');
      if (!Array.isArray(val) || typeof idx !== 'number' || !Number.isInteger(idx)) {
        throw new Error('un indice de liste doit etre un nombre entier');
      }
      const resolved = idx < 0 ? val.length + idx : idx;
      if (resolved < 0 || resolved >= val.length) {
        throw new Error('indice de liste hors limites');
      }
      val = val[resolved];
    }
    return val;
  }

  private parsePrimary(): Mo2Value {
    const tok = this.peek();

    if (tok.type === 'number') {
      this.consume();
      return Number(tok.value);
    }

    if (tok.type === 'string') {
      this.consume();
      return tok.value;
    }

    if (tok.type === 'dollar') {
      this.consume();
      if (!(tok.value in this.memory)) {
        throw new Error(`la variable ${tok.value} n'existe pas`);
      }
      return this.memory[tok.value];
    }

    if (tok.type === 'lparen') {
      this.consume();
      const val = this.objects !== null ? this.parseOr() : this.parseAdd();
      this.expect('rparen', 'parenthese ) manquante');
      return val;
    }

    if (tok.type === 'lbracket') {
      this.consume();
      const items: Mo2Value[] = [];
      if (this.peek().type !== 'rbracket') {
        items.push(this.parseAdd());
        while (this.peek().type === 'comma') {
          this.consume();
          items.push(this.parseAdd());
        }
      }
      this.expect('rbracket', 'crochet ] manquant');
      return items;
    }

    if (tok.type === 'ident') {
      this.consume();
      if (tok.value === 'true' || tok.value === 'True') return true;
      if (tok.value === 'false' || tok.value === 'False') return false;

      if (tok.value === 'random' && this.peek().type === 'lparen') {
        this.consume();
        const min = this.parseAdd();
        this.expect('comma', 'random exige deux arguments separes par une virgule');
        const max = this.parseAdd();
        this.expect('rparen', 'parenthese ) manquante');
        if (
          typeof min !== 'number' ||
          typeof max !== 'number' ||
          !Number.isInteger(min) ||
          !Number.isInteger(max) ||
          min > max
        ) {
          throw new Error("random exige deux nombres entiers dans l'ordre croissant");
        }
        return Math.floor(Math.random() * (max - min + 1)) + min;
      }

      if (tok.value === 'touch' && this.objects !== null && this.peek().type === 'lparen') {
        this.consume();
        const nameA = this.parseTouchArg();
        this.expect('comma', 'touch exige deux noms d objets');
        const nameB = this.parseTouchArg();
        this.expect('rparen', 'parenthese ) manquante');
        const objA = this.objects.find((o) => o.name === nameA);
        const objB = this.objects.find((o) => o.name === nameB);
        if (!objA || !objB) {
          const missing = !objA ? nameA : nameB;
          throw new Error(`le nom ${missing} n'existe pas`);
        }
        if (objA.detruit || objB.detruit) return false;
        return rectsOverlap(objA, objB);
      }

      throw new Error(`il manque $ devant la variable ${tok.value}`);
    }

    throw new Error('expression invalide');
  }

  private parseTouchArg(): string {
    const tok = this.peek();
    if (tok.type === 'ident') {
      this.consume();
      return tok.value;
    }
    return String(this.parseAdd());
  }
}

export function evalVariableExpression(expression: string, memory: Record<string, Mo2Value>): Mo2Value {
  const tokens = tokenize(String(expression));
  const parser = new ExprParser(tokens, memory, null);
  return parser.parseFull(false);
}

export function evalCondition(
  expression: string | null,
  memory: Record<string, Mo2Value>,
  objects: Mo2Object[]
): boolean {
  if (expression === null || !String(expression).trim()) {
    throw new Error('condition manquante');
  }
  const tokens = tokenize(String(expression));
  const parser = new ExprParser(tokens, memory, objects);
  return Boolean(parser.parseFull(true));
}

export function parseAssignment(
  instruction: string,
  memory: Record<string, Mo2Value>
): [string, Mo2Value] {
  const parts = instruction.split('<<');
  if (parts.length !== 2) {
    throw new Error('une affectation doit contenir un seul <<');
  }
  const name = parts[0].trim();
  const expr = parts[1].trim();
  if (!/^[A-Za-z_][A-Za-z0-9_]*$/.test(name)) {
    throw new Error('nom de variable invalide : utilise des lettres sans espace ni accent');
  }
  if (name === 'true' || name === 'false') {
    throw new Error(`le nom ${name} est reserve aux booleens`);
  }
  if (!expr) {
    throw new Error('valeur manquante apres <<');
  }
  const val = evalVariableExpression(expr, memory);
  return [name, val];
}

export function resolvePropertyExpression(
  value: Mo2Value,
  memory: Record<string, Mo2Value>,
  propName: string
): Mo2Value {
  if (typeof value !== 'string' || !value.includes('$')) {
    return value;
  }
  const exact = /^\s*\$([A-Za-z_][A-Za-z0-9_]*)\s*$/.exec(value);
  if (exact) {
    const name = exact[1];
    if (!(name in memory)) {
      throw new Error(`la variable ${name} n'existe pas`);
    }
    return memory[name];
  }
  try {
    return evalVariableExpression(value, memory);
  } catch (err) {
    const msg = err instanceof Error ? err.message : String(err);
    throw new Error(`calcul invalide dans ${propName} : ${msg}`);
  }
}
