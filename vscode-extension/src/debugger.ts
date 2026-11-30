import * as vscode from 'vscode';

export interface Mc6809Regs {
    A: number;
    B: number;
    D: number;
    X: number;
    Y: number;
    U: number;
    S: number;
    PC: number;
    DP: number;
    CC: number;
}

export function hex8(v: number): string {
    return '0x' + (v & 0xff).toString(16).toUpperCase().padStart(2, '0');
}

export function hex16(v: number): string {
    return '0x' + (v & 0xffff).toString(16).toUpperCase().padStart(4, '0');
}

export function formatCcFlags(cc: number): string {
    const names = ['E', 'F', 'H', 'I', 'N', 'Z', 'V', 'C'];
    const bits: string[] = [];
    for (let i = 0; i < 8; i++) {
        const bit = (cc >> (7 - i)) & 1;
        bits.push(`${names[i]}=${bit}`);
    }
    return bits.join(' ');
}

export async function fetchMc6809Registers(session: vscode.DebugSession): Promise<Mc6809Regs | null> {
    try {
        const threadsRes = await session.customRequest('threads');
        const threadId = threadsRes?.threads?.at(0)?.id ?? 1;
        const stackRes = await session.customRequest('stackTrace', { threadId, startFrame: 0, levels: 1 });
        const frameId = stackRes?.stackFrames?.at(0)?.id;
        if (frameId === undefined) {
            return null;
        }

        const scopesRes = await session.customRequest('scopes', { frameId });
        const regScope = (scopesRes?.scopes ?? []).find((s: any) =>
            String(s.name).toLowerCase().includes('register')
        );
        if (!regScope) {
            return null;
        }

        const varsRes = await session.customRequest('variables', {
            variablesReference: regScope.variablesReference
        });

        const allVars: any[] = [];
        for (const item of varsRes?.variables ?? []) {
            if (item.variablesReference && item.variablesReference > 0) {
                const subRes = await session.customRequest('variables', {
                    variablesReference: item.variablesReference
                });
                allVars.push(...(subRes?.variables ?? []));
            } else {
                allVars.push(item);
            }
        }

        const rawMap: Record<string, number> = {};
        for (const v of allVars) {
            const name = String(v.name).toLowerCase().trim();
            const valStr = String(v.value).trim();
            const hexMatch = valStr.match(/^0x([0-9a-fA-F]+)/);
            const decMatch = valStr.match(/^(-?\d+)/);
            let num = 0;
            if (hexMatch && hexMatch.at(1)) {
                num = parseInt(hexMatch.at(1)!, 16);
            } else if (decMatch && decMatch.at(1)) {
                num = parseInt(decMatch.at(1)!, 10) >>> 0;
            }
            rawMap[name] = num;
        }

        // MC6809 ネイティブレジスタ名 (cc, a, b, dp, x, y, u, s, pc) を優先取得
        const A = (rawMap['a'] ?? rawMap['d0'] ?? 0) & 0xff;
        const B = (rawMap['b'] ?? rawMap['d1'] ?? 0) & 0xff;
        const DP = (rawMap['dp'] ?? rawMap['d2'] ?? 0) & 0xff;
        const CC = (rawMap['cc'] ?? rawMap['d3'] ?? 0) & 0xff;
        const D = rawMap['d'] !== undefined
            ? (rawMap['d'] & 0xffff)
            : (rawMap['d4'] !== undefined ? (rawMap['d4'] & 0xffff) : ((A << 8) | B));
        const X = (rawMap['x'] ?? rawMap['a0'] ?? 0) & 0xffff;
        const Y = (rawMap['y'] ?? rawMap['a1'] ?? 0) & 0xffff;
        const U = (rawMap['u'] ?? rawMap['a2'] ?? 0) & 0xffff;
        const S = (rawMap['s'] ?? rawMap['sp'] ?? rawMap['a7'] ?? 0) & 0xffff;
        const PC = (rawMap['pc'] ?? 0) & 0xffff;

        return { A, B, D, X, Y, U, S, PC, DP, CC };
    } catch {
        return null;
    }
}
