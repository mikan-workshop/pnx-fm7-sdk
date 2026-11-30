import * as vscode from 'vscode';
// 1. import に setTargetStopped を追加
import {
    Mc6809Regs,
    hex8,
    hex16,
    formatCcFlags,
    fetchMc6809Registers
} from './debugger';

class RegItem extends vscode.TreeItem {
    constructor(label: string, valueText: string, tooltip?: string) {
        super(label, vscode.TreeItemCollapsibleState.None);
        this.description = valueText;
        this.tooltip = tooltip ?? `${label}: ${valueText}`;
        this.iconPath = new vscode.ThemeIcon('symbol-variable');
    }
}

class Fm7RegistersProvider implements vscode.TreeDataProvider<RegItem> {
    private _onDidChangeTreeData = new vscode.EventEmitter<RegItem | undefined | void>();
    readonly onDidChangeTreeData = this._onDidChangeTreeData.event;
    private regs: Mc6809Regs | null = null;

    refresh(): void {
        const session = vscode.debug.activeDebugSession;
        if (!session) {
            this.regs = null;
            this._onDidChangeTreeData.fire();
            return;
        }
        fetchMc6809Registers(session).then((r) => {
            this.regs = r;
            this._onDidChangeTreeData.fire();
        });
    }

    clear(): void {
        this.regs = null;
        this._onDidChangeTreeData.fire();
    }

    getTreeItem(element: RegItem): vscode.TreeItem {
        return element;
    }

    getChildren(): RegItem[] {
        if (!this.regs) {
            return [new RegItem('Status', 'ブレーク停止時に表示されます')];
        }
        const r = this.regs;
        return [
            new RegItem('PC', hex16(r.PC), 'Program Counter (16-bit)'),
            new RegItem('D', `${hex16(r.D)}  (A=${hex8(r.A)}, B=${hex8(r.B)})`, '16-bit Accumulator D (A:B)'),
            new RegItem('A', `${hex8(r.A)}  (${r.A})`, '8-bit Accumulator A'),
            new RegItem('B', `${hex8(r.B)}  (${r.B})`, '8-bit Accumulator B'),
            new RegItem('X', hex16(r.X), 'Index Register X'),
            new RegItem('Y', hex16(r.Y), 'Index Register Y'),
            new RegItem('U', hex16(r.U), 'User Stack Pointer / Frame Pointer'),
            new RegItem('S', hex16(r.S), 'Hardware Stack Pointer'),
            new RegItem('DP', hex8(r.DP), 'Direct Page Register'),
            new RegItem('CC', `${hex8(r.CC)}  [${formatCcFlags(r.CC)}]`, 'Condition Code Flags')
        ];
    }
}

class MemLineItem extends vscode.TreeItem {
    constructor(label: string, description: string) {
        super(label, vscode.TreeItemCollapsibleState.None);
        this.description = description;
    }
}

class Fm7MemoryProvider implements vscode.TreeDataProvider<MemLineItem> {
    private _onDidChangeTreeData = new vscode.EventEmitter<MemLineItem | undefined | void>();
    readonly onDidChangeTreeData = this._onDidChangeTreeData.event;
    private baseAddr: number = 0x6000;
    private lines: MemLineItem[] = [];

    setAddress(addr: number): void {
        this.baseAddr = addr & 0xffff;
        this.refresh();
    }

    getAddress(): number {
        return this.baseAddr;
    }

    clear(): void {
        this.lines = [];
        this._onDidChangeTreeData.fire();
    }

    async refresh(): Promise<void> {
        const session = vscode.debug.activeDebugSession;
        if (!session) {
            this.lines = [];
            this._onDidChangeTreeData.fire();
            return;
        }
        try {
            const res = await session.customRequest('readMemory', {
                memoryReference: `0x${this.baseAddr.toString(16)}`,
                count: 128
            });
            const b64: string = String(res?.data ?? '');
            const buf = Buffer.from(b64, 'base64');

            if (buf.length === 0) {
                this.lines = [new MemLineItem(hex16(this.baseAddr), '読み取り待機中（ブレーク停止で更新）')];
            } else {
                const newLines: MemLineItem[] = [];
                for (let offset = 0; offset < buf.length; offset += 8) {
                    const slice = Array.from(buf.subarray(offset, offset + 8));
                    const addrStr = hex16((this.baseAddr + offset) & 0xffff);
                    const hexPart = slice.map((b) => b.toString(16).toUpperCase().padStart(2, '0')).join(' ');
                    const asciiPart = slice
                        .map((b) => (b >= 0x20 && b <= 0x7e ? String.fromCharCode(b) : '.'))
                        .join('');
                    newLines.push(new MemLineItem(`${addrStr}:`, `${hexPart.padEnd(24, ' ')} | ${asciiPart}`));
                }
                this.lines = newLines;
            }
        } catch {
            this.lines = [new MemLineItem(hex16(this.baseAddr), '読み取りエラー（停止中に再試行してください）')];
        }
        this._onDidChangeTreeData.fire();
    }

    getTreeItem(element: MemLineItem): vscode.TreeItem {
        return element;
    }

    getChildren(): MemLineItem[] {
        if (this.lines.length === 0) {
            return [new MemLineItem(hex16(this.baseAddr), 'ブレーク停止時にメモリダンプを表示します')];
        }
        return this.lines;
    }
}

export function activate(context: vscode.ExtensionContext) {
    const registersProvider = new Fm7RegistersProvider();
    const memoryProvider = new Fm7MemoryProvider();

    vscode.window.registerTreeDataProvider('fm7RegistersView', registersProvider);
    vscode.window.registerTreeDataProvider('fm7MemoryView', memoryProvider);

    context.subscriptions.push(
        vscode.debug.registerDebugAdapterTrackerFactory('cppdbg', {
            createDebugAdapterTracker() {
                return {
                    onDidSendMessage(message: any) {
                        if (message?.type === 'event' && message?.event === 'stopped') {
                            registersProvider.refresh();
                            memoryProvider.refresh();
                        }
                    },
                    onWillStopSession() {
                        registersProvider.clear();
                        memoryProvider.clear();
                    }
                };
            }
        })
    );

    context.subscriptions.push(
        vscode.commands.registerCommand('fm7.refreshRegisters', () => {
            registersProvider.refresh();
            memoryProvider.refresh();
        }),

        vscode.commands.registerCommand('fm7.setMemoryAddress', async () => {
            const input = await vscode.window.showInputBox({
                prompt: '表示する開始アドレス（16進数）を入力してください',
                value: `0x${memoryProvider.getAddress().toString(16).toUpperCase()}`,
                placeHolder: '0x6000 または 0x5000'
            });
            if (!input) {
                return;
            }
            const cleaned = input.trim().replace(/^&H/i, '0x');
            const parsed = parseInt(cleaned, 16);
            if (!isNaN(parsed)) {
                memoryProvider.setAddress(parsed);
            } else {
                vscode.window.showErrorMessage('有効な16進アドレスを入力してください（例: 0x6000, 0x5000, &H6000）');
            }
        }),
    );
}

export function deactivate() {}
