/**
 * Process State Transition Simulator — Web Visualizer & Presentation Engine
 * Pure UI presentation controller and SVG visualizer matching C++ Kernel architecture.
 */

// Color map for processes
const PROCESS_COLORS = [
    '#3b82f6', '#10b981', '#f59e0b', '#ec4899',
    '#8b5cf6', '#06b6d4', '#f97316', '#64748b'
];

// 5-State Transition Validation (Mirroring StateManager.cpp)
const StateManager = {
    isValidTransition(from, to) {
        if (from === 'NEW') return to === 'READY';
        if (from === 'READY') return to === 'RUNNING';
        if (from === 'RUNNING') return to === 'READY' || to === 'WAITING' || to === 'TERMINATED';
        if (from === 'WAITING') return to === 'READY';
        if (from === 'TERMINATED') return false;
        return false;
    },

    defaultReason(from, to) {
        if (from === 'NEW' && to === 'READY') return 'Process Admitted by Long-Term Scheduler';
        if (from === 'READY' && to === 'RUNNING') return 'CPU Allocated by Dispatcher';
        if (from === 'RUNNING' && to === 'READY') return 'CPU Preemption (Quantum Expired)';
        if (from === 'RUNNING' && to === 'WAITING') return 'I/O Request';
        if (from === 'WAITING' && to === 'READY') return 'I/O Completed';
        if (from === 'RUNNING' && to === 'TERMINATED') return 'Process Completed';
        return 'State Change';
    },

    explain(from, to, name = 'Process') {
        if (from === 'NEW' && to === 'READY') {
            return `${name} was admitted by the Long-Term Scheduler and placed into the Ready Queue in main memory.`;
        }
        if (from === 'READY' && to === 'RUNNING') {
            return `CPU dispatcher selected and allocated the CPU to ${name}; it begins executing instructions.`;
        }
        if (from === 'RUNNING' && to === 'READY') {
            return `${name} was preempted (time quantum expired or higher-priority job arrived). It is returned to the Ready Queue.`;
        }
        if (from === 'RUNNING' && to === 'WAITING') {
            return `${name} requested an I/O operation. The CPU cannot wait for slow I/O, so the OS moves it to the WAITING queue.`;
        }
        if (from === 'WAITING' && to === 'READY') {
            return `${name} finished its I/O operation. It is now ready to compute again and re-enters the Ready Queue.`;
        }
        if (from === 'RUNNING' && to === 'TERMINATED') {
            return `${name} completed all CPU execution. The OS deallocates its memory and marks it TERMINATED.`;
        }
        return `Invalid transition from ${from} to ${to}. The OS state model does not allow this move.`;
    }
};

// Scenario Presets (Mirroring Presets.cpp)
const SCENARIO_PRESETS = {
    1: {
        id: 1,
        title: "Normal Execution (Single Process, No I/O)",
        description: "Demonstrates linear process life cycle: NEW -> READY -> RUNNING -> TERMINATED.",
        processes: [
            { pid: 1, name: "P1", priority: 1, arrival: 0, burst: 4, ioAfter: 0, ioTime: 0 }
        ]
    },
    2: {
        id: 2,
        title: "Process with I/O (Full 5-State Life Cycle)",
        description: "Demonstrates blocking for I/O and wake-up: NEW -> READY -> RUNNING -> WAITING -> READY -> RUNNING -> TERMINATED.",
        processes: [
            { pid: 1, name: "P1", priority: 1, arrival: 0, burst: 5, ioAfter: 2, ioTime: 3 }
        ]
    },
    3: {
        id: 3,
        title: "Preemption with Round Robin",
        description: "Demonstrates time-slice expiration and fair context switching between multiple processes.",
        processes: [
            { pid: 1, name: "P1", priority: 1, arrival: 0, burst: 4, ioAfter: 0, ioTime: 0 },
            { pid: 2, name: "P2", priority: 1, arrival: 0, burst: 4, ioAfter: 0, ioTime: 0 },
            { pid: 3, name: "P3", priority: 1, arrival: 1, burst: 2, ioAfter: 0, ioTime: 0 }
        ]
    },
    4: {
        id: 4,
        title: "Convoy Effect in FCFS",
        description: "Demonstrates how a long CPU-bound process arriving first severely delays shorter subsequent jobs.",
        processes: [
            { pid: 1, name: "P1 (Long)", priority: 1, arrival: 0, burst: 12, ioAfter: 0, ioTime: 0 },
            { pid: 2, name: "P2 (Short)", priority: 1, arrival: 1, burst: 2, ioAfter: 0, ioTime: 0 },
            { pid: 3, name: "P3 (Short)", priority: 1, arrival: 2, burst: 2, ioAfter: 0, ioTime: 0 }
        ]
    },
    5: {
        id: 5,
        title: "Mixed CPU-Bound and I/O-Bound Workload",
        description: "Demonstrates interleaving of CPU bursts, I/O wait queues, and scheduling preemption.",
        processes: [
            { pid: 1, name: "P1", priority: 3, arrival: 0, burst: 6, ioAfter: 2, ioTime: 3 },
            { pid: 2, name: "P2", priority: 1, arrival: 1, burst: 4, ioAfter: 0, ioTime: 0 },
            { pid: 3, name: "P3", priority: 2, arrival: 2, burst: 5, ioAfter: 3, ioTime: 2 },
            { pid: 4, name: "P4", priority: 4, arrival: 4, burst: 2, ioAfter: 0, ioTime: 0 }
        ]
    }
};

// Simulation Engine State
class SimulatorEngine {
    constructor() {
        this.clock = 0;
        this.algorithm = 'rr'; // 'rr', 'srtf', 'fcfs', 'sjf', 'priority'
        this.quantum = 3;
        this.running = false;
        this.speed = 1000; // ms per tick
        this.timer = null;

        this.processes = [];
        this.readyQueue = [];
        this.waitingQueue = [];
        this.runningPid = -1;
        this.lastRunningPid = -1;
        this.contextSwitches = 0;
        this.currentSlice = 0;
        this.timeline = [];

        this.eventLogs = [];
        this.lastTransition = null; // { from, to, pid, name, reason }
    }

    reset() {
        this.stop();
        this.clock = 0;
        this.readyQueue = [];
        this.waitingQueue = [];
        this.runningPid = -1;
        this.lastRunningPid = -1;
        this.contextSwitches = 0;
        this.currentSlice = 0;
        this.timeline = [];
        this.lastTransition = null;

        this.processes.forEach((p, idx) => {
            p.state = 'NEW';
            p.remaining = p.burst;
            p.cpuUsed = 0;
            p.cpuRunBeforeIo = 0;
            p.ioTriggered = false;
            p.ioDoneTime = -1;
            p.totalIoTime = 0;
            p.completionTime = 0;
            p.waitingTime = 0;
            p.turnaroundTime = 0;
            p.responseTime = -1;
            p.transitionCount = 0;
            p.pc = 100;
            p.color = PROCESS_COLORS[idx % PROCESS_COLORS.length];
            p.ax = ((p.pid * 17 + 0x10) & 0xFFFF);
            p.bx = ((p.priority * 31 + 0x20) & 0xFFFF);
            p.cx = ((p.burst * 7 + 0x30) & 0xFFFF);
        });

        this.logEvent(0, 'Simulation Reset', 'All processes re-initialized in NEW state.', 'info');
    }

    loadScenario(scenarioId) {
        if (SCENARIO_PRESETS[scenarioId]) {
            const sc = SCENARIO_PRESETS[scenarioId];
            this.processes = sc.processes.map((p, idx) => ({
                ...p,
                state: 'NEW',
                remaining: p.burst,
                cpuUsed: 0,
                cpuRunBeforeIo: 0,
                ioTriggered: false,
                ioDoneTime: -1,
                totalIoTime: 0,
                completionTime: 0,
                waitingTime: 0,
                turnaroundTime: 0,
                responseTime: -1,
                transitionCount: 0,
                pc: 100,
                color: PROCESS_COLORS[idx % PROCESS_COLORS.length],
                ax: ((p.pid * 17 + 0x10) & 0xFFFF),
                bx: ((p.priority * 31 + 0x20) & 0xFFFF),
                cx: ((p.burst * 7 + 0x30) & 0xFFFF)
            }));
            this.reset();
            this.logEvent(0, `Loaded Scenario ${sc.id}: ${sc.title}`, sc.description, 'info');
        }
    }

    logEvent(time, msg, explanation, type = 'info') {
        this.eventLogs.unshift({ time, msg, explanation, type });
        if (this.eventLogs.length > 100) this.eventLogs.pop();
    }

    changeState(p, targetState, reason = '') {
        const from = p.state;
        if (!StateManager.isValidTransition(from, targetState)) {
            this.logEvent(this.clock, `[REJECTED] PID ${p.pid} (${p.name}): ${from} -> ${targetState}`,
                `The OS state machine rejects this transition. Valid moves from ${from} do not include ${targetState}.`, 'error');
            return false;
        }

        p.state = targetState;
        p.transitionCount++;
        const exp = StateManager.explain(from, targetState, p.name);
        const logReason = reason || StateManager.defaultReason(from, targetState);
        this.lastTransition = { from, to: targetState, pid: p.pid, name: p.name, reason: logReason, explanation: exp };
        this.logEvent(this.clock, `${p.name} (PID ${p.pid}): ${from} -> ${targetState}`, exp, 'success');
        return true;
    }

    isCompleted() {
        return this.processes.length > 0 && this.processes.every(p => p.state === 'TERMINATED');
    }

    step() {
        if (this.isCompleted()) {
            this.stop();
            return;
        }

        const t = this.clock;

        // 1. Admissions at clock t (NEW -> READY)
        this.processes.forEach(p => {
            if (p.state === 'NEW' && p.arrival <= t) {
                if (this.changeState(p, 'READY', 'Process Admitted')) {
                    this.readyQueue.push(p.pid);
                }
            }
        });

        // 2. I/O Wakeups at clock t (WAITING -> READY)
        const remWaiting = [];
        this.waitingQueue.forEach(pid => {
            const p = this.processes.find(x => x.pid === pid);
            if (p && p.ioDoneTime <= t) {
                if (this.changeState(p, 'READY', 'I/O Completed')) {
                    this.readyQueue.push(p.pid);
                }
            } else {
                remWaiting.push(pid);
            }
        });
        this.waitingQueue = remWaiting;

        // 3. SRTF Preemption Check
        if (this.algorithm === 'srtf' && this.runningPid !== -1 && this.readyQueue.length > 0) {
            const curP = this.processes.find(x => x.pid === this.runningPid);
            let shortestPid = this.readyQueue[0];
            let shortestRem = this.processes.find(x => x.pid === shortestPid).remaining;

            this.readyQueue.forEach(qpid => {
                const qp = this.processes.find(x => x.pid === qpid);
                if (qp.remaining < shortestRem) {
                    shortestPid = qpid;
                    shortestRem = qp.remaining;
                }
            });

            if (curP && shortestRem < curP.remaining) {
                this.changeState(curP, 'READY', 'Preempted by shorter job');
                this.readyQueue.push(curP.pid);
                this.runningPid = -1;
                this.currentSlice = 0;
            }
        }

        // 4. Dispatch from Ready Queue if CPU is Idle
        if (this.runningPid === -1 && this.readyQueue.length > 0) {
            let chosenPid = this.readyQueue[0];
            let chosenIdx = 0;

            if (this.algorithm === 'srtf' || this.algorithm === 'sjf') {
                let minRem = this.processes.find(x => x.pid === chosenPid).remaining;
                this.readyQueue.forEach((qpid, idx) => {
                    const qp = this.processes.find(x => x.pid === qpid);
                    if (qp.remaining < minRem) {
                        minRem = qp.remaining;
                        chosenPid = qpid;
                        chosenIdx = idx;
                    }
                });
            } else if (this.algorithm === 'priority') {
                let bestPri = this.processes.find(x => x.pid === chosenPid).priority;
                this.readyQueue.forEach((qpid, idx) => {
                    const qp = this.processes.find(x => x.pid === qpid);
                    if (qp.priority < bestPri) { // Smaller number = higher priority
                        bestPri = qp.priority;
                        chosenPid = qpid;
                        chosenIdx = idx;
                    }
                });
            }

            this.readyQueue.splice(chosenIdx, 1);
            const chosen = this.processes.find(x => x.pid === chosenPid);

            if (chosen && this.changeState(chosen, 'RUNNING', 'CPU Allocated')) {
                this.runningPid = chosen.pid;
                if (chosen.responseTime < 0) {
                    chosen.responseTime = t - chosen.arrival;
                }

                if (this.lastRunningPid !== -1 && this.lastRunningPid !== chosen.pid) {
                    this.contextSwitches++;
                    const prevP = this.processes.find(x => x.pid === this.lastRunningPid);
                    const prevName = prevP ? prevP.name : 'previous';
                    this.logEvent(t, `Context Switch #${this.contextSwitches}`,
                        `OS saved ${prevName} context (registers/PC) and loaded ${chosen.name} PCB into CPU core.`, 'warning');
                }

                chosen.ax = (chosen.ax + 0x101 + chosen.cpuUsed) & 0xFFFF;
                chosen.bx = (chosen.bx + 0x053 + this.contextSwitches) & 0xFFFF;
                chosen.cx = (chosen.remaining * 4 + 0x07) & 0xFFFF;

                this.lastRunningPid = chosen.pid;
                this.currentSlice = 0;
            }
        }

        // 5. Execute 1 CPU cycle in [t, t+1)
        let preemptPending = -1;
        const runningP = this.processes.find(x => x.pid === this.runningPid);

        if (runningP) {
            runningP.remaining--;
            runningP.cpuUsed++;
            runningP.cpuRunBeforeIo++;
            runningP.pc += 4;
            this.currentSlice++;

            // Gantt Slice
            if (this.timeline.length > 0 && this.timeline[this.timeline.length - 1].pid === runningP.pid && this.timeline[this.timeline.length - 1].end === t) {
                this.timeline[this.timeline.length - 1].end = t + 1;
            } else {
                this.timeline.push({
                    pid: runningP.pid,
                    name: runningP.name,
                    start: t,
                    end: t + 1,
                    color: runningP.color
                });
            }
        } else {
            // IDLE Slice
            if (this.timeline.length > 0 && this.timeline[this.timeline.length - 1].pid === -1 && this.timeline[this.timeline.length - 1].end === t) {
                this.timeline[this.timeline.length - 1].end = t + 1;
            } else {
                this.timeline.push({
                    pid: -1,
                    name: 'IDLE',
                    start: t,
                    end: t + 1,
                    color: '#64748b'
                });
            }
        }

        // 6. Clock advances
        this.clock = t + 1;

        // 7. Handle Termination, I/O Request, or Quantum Expiration at t+1
        if (runningP) {
            if (runningP.remaining === 0) {
                this.changeState(runningP, 'TERMINATED', 'Process Completed');
                runningP.completionTime = this.clock;
                runningP.turnaroundTime = runningP.completionTime - runningP.arrival;
                runningP.waitingTime = runningP.turnaroundTime - runningP.burst - runningP.totalIoTime;
                this.runningPid = -1;
                this.currentSlice = 0;
            } else if (runningP.ioAfter > 0 && !runningP.ioTriggered && runningP.cpuRunBeforeIo >= runningP.ioAfter) {
                this.changeState(runningP, 'WAITING', 'I/O Request');
                runningP.ioTriggered = true;
                runningP.ioDoneTime = this.clock + runningP.ioTime;
                runningP.totalIoTime += runningP.ioTime;
                this.waitingQueue.push(runningP.pid);
                this.runningPid = -1;
                this.currentSlice = 0;
            } else if (this.algorithm === 'rr' && this.currentSlice >= this.quantum) {
                this.changeState(runningP, 'READY', 'CPU Preemption (quantum expired)');
                preemptPending = runningP.pid;
                this.runningPid = -1;
                this.currentSlice = 0;
            }
        }

        // 8. Admissions & Wakeups occurring right at boundary t+1
        this.processes.forEach(p => {
            if (p.state === 'NEW' && p.arrival <= this.clock) {
                if (this.changeState(p, 'READY', 'Process Admitted')) {
                    this.readyQueue.push(p.pid);
                }
            }
        });

        const nextRemWaiting = [];
        this.waitingQueue.forEach(pid => {
            const p = this.processes.find(x => x.pid === pid);
            if (p && p.ioDoneTime <= this.clock) {
                if (this.changeState(p, 'READY', 'I/O Completed')) {
                    this.readyQueue.push(p.pid);
                }
            } else {
                nextRemWaiting.push(pid);
            }
        });
        this.waitingQueue = nextRemWaiting;

        // Preempted process joins the back of ready queue after wakeups/admissions
        if (preemptPending !== -1) {
            this.readyQueue.push(preemptPending);
        }

        if (this.isCompleted()) {
            this.stop();
            this.logEvent(this.clock, 'All Processes Finished Execution.', 'Simulation complete. Performance metrics summarized below.', 'info');
        }
    }

    start() {
        if (this.running || this.isCompleted()) return;
        this.running = true;
        this.timer = setInterval(() => {
            this.step();
            updateUI();
        }, this.speed);
    }

    stop() {
        this.running = false;
        if (this.timer) {
            clearInterval(this.timer);
            this.timer = null;
        }
    }
}

// Global Engine Instance
const engine = new SimulatorEngine();

// UI Sync & Rendering
function updateUI() {
    // 1. Clock Display
    document.getElementById('clock-display').innerText = `t = ${engine.clock}`;

    // 2. Play / Pause Button state
    const playBtn = document.getElementById('btn-play-pause');
    const playIcon = document.getElementById('play-icon');
    const playText = document.getElementById('play-text');
    if (engine.running) {
        playBtn.classList.replace('btn-orange', 'btn-cream');
        playIcon.innerText = '⏸';
        playText.innerText = 'Pause';
    } else {
        playBtn.classList.replace('btn-cream', 'btn-orange');
        playIcon.innerText = '▶';
        playText.innerText = 'Play';
    }

    // 3. Render State Diagram SVG Nodes & Process Chips
    renderStateDiagram();

    // 4. Active CPU Core & Registers
    const cpuStatusPill = document.getElementById('cpu-status-pill');
    const cpuName = document.getElementById('cpu-proc-name');
    const cpuBar = document.getElementById('cpu-burst-bar');
    const regPc = document.getElementById('reg-pc');
    const regAx = document.getElementById('reg-ax');
    const regBx = document.getElementById('reg-bx');
    const regCx = document.getElementById('reg-cx');
    const csCounterBadge = document.getElementById('cs-counter-badge');
    const csBanner = document.getElementById('cs-banner');

    csCounterBadge.innerText = `Context Switches: ${engine.contextSwitches}`;

    const runningProc = engine.processes.find(p => p.pid === engine.runningPid);
    if (runningProc) {
        cpuStatusPill.innerText = `RUNNING`;
        cpuStatusPill.className = 'cpu-state-pill RUNNING';
        cpuName.innerText = `${runningProc.name} (PID ${runningProc.pid})`;
        const pct = Math.min(100, Math.round((runningProc.cpuUsed / runningProc.burst) * 100));
        cpuBar.style.width = `${pct}%`;

        regPc.innerText = `0x${runningProc.pc.toString(16).toUpperCase().padStart(4, '0')} (${runningProc.pc})`;
        regAx.innerText = `0x${runningProc.ax.toString(16).toUpperCase().padStart(4, '0')}`;
        regBx.innerText = `0x${runningProc.bx.toString(16).toUpperCase().padStart(4, '0')}`;
        regCx.innerText = `0x${runningProc.cx.toString(16).toUpperCase().padStart(4, '0')}`;

        csBanner.innerHTML = `<span>⚡ Running <strong>${runningProc.name}</strong> | Slice: ${engine.currentSlice}/${engine.quantum}</span>`;
    } else {
        cpuStatusPill.innerText = 'IDLE';
        cpuStatusPill.className = 'cpu-state-pill IDLE';
        cpuName.innerText = 'CPU IDLE';
        cpuBar.style.width = '0%';
        csBanner.innerHTML = `<span>⏳ CPU Idle (Awaiting ready processes)</span>`;
    }

    // 5. Ready Queue & Waiting Queue Tracks
    const readyTrack = document.getElementById('ready-queue-track');
    const readyLen = document.getElementById('ready-q-len');
    const totalQueuedTag = document.getElementById('total-queued-tag');
    readyLen.innerText = `${engine.readyQueue.length} processes`;
    totalQueuedTag.innerText = `${engine.readyQueue.length + engine.waitingQueue.length} Queued`;

    if (engine.readyQueue.length === 0) {
        readyTrack.innerHTML = '<span class="queue-empty-text">(Ready queue is empty)</span>';
    } else {
        readyTrack.innerHTML = engine.readyQueue.map(pid => {
            const p = engine.processes.find(x => x.pid === pid);
            return p ? `
                <div class="queue-card-pill" style="border-left: 4px solid ${p.color};">
                    <span>${p.name}</span>
                    <small style="color:var(--ink-muted);font-weight:700;">(Rem: ${p.remaining})</small>
                </div>
            ` : '';
        }).join('');
    }

    const waitingTrack = document.getElementById('waiting-queue-track');
    const waitingLen = document.getElementById('waiting-q-len');
    waitingLen.innerText = `${engine.waitingQueue.length} processes`;

    if (engine.waitingQueue.length === 0) {
        waitingTrack.innerHTML = '<span class="queue-empty-text">(No processes blocked on I/O)</span>';
    } else {
        waitingTrack.innerHTML = engine.waitingQueue.map(pid => {
            const p = engine.processes.find(x => x.pid === pid);
            const left = p ? Math.max(0, p.ioDoneTime - engine.clock) : 0;
            return p ? `
                <div class="queue-card-pill" style="border-left: 4px solid var(--state-waiting);">
                    <span>${p.name}</span>
                    <small style="color:var(--state-waiting);font-weight:700;">(I/O Left: ${left}t)</small>
                </div>
            ` : '';
        }).join('');
    }

    // 6. PCB Table
    const tbody = document.getElementById('pcb-tbody');
    document.getElementById('proc-total-count').innerText = `${engine.processes.length} Processes`;
    tbody.innerHTML = engine.processes.map(p => {
        let ioDesc = 'None';
        if (p.ioAfter > 0 && p.ioTime > 0) {
            ioDesc = `After ${p.ioAfter}t for ${p.ioTime}t`;
        }

        return `
            <tr>
                <td><strong>${p.pid}</strong></td>
                <td><span style="display:inline-block;width:10px;height:10px;border-radius:50%;background:${p.color};border:1px solid var(--ink);margin-right:6px;"></span>${p.name}</td>
                <td><span class="badge-state ${p.state}">${p.state}</span></td>
                <td>${p.arrival}</td>
                <td>${p.burst}</td>
                <td><strong>${p.remaining}</strong></td>
                <td>${p.priority}</td>
                <td><small style="color:var(--ink-muted);">${ioDesc}</small></td>
                <td>${p.waitingTime}</td>
                <td>${p.turnaroundTime}</td>
                <td>
                    <button class="btn-sm-action" onclick="openPcbModal(${p.pid})">Inspect</button>
                </td>
            </tr>
        `;
    }).join('');

    // 7. Manual PID Dropdown
    const manualSelect = document.getElementById('manual-pid-select');
    const currentManualPid = manualSelect.value;
    manualSelect.innerHTML = engine.processes.map(p => `
        <option value="${p.pid}" ${p.pid == currentManualPid ? 'selected' : ''}>${p.name} (PID ${p.pid}) [${p.state}]</option>
    `).join('');

    // 8. Performance Metrics Dashboard
    let totalWait = 0, totalTat = 0, totalResp = 0, totalBusy = 0;
    const n = engine.processes.length;

    engine.processes.forEach(p => {
        totalWait += p.waitingTime;
        totalTat += p.turnaroundTime;
        totalResp += (p.responseTime < 0 ? 0 : p.responseTime);
        totalBusy += p.cpuUsed;
    });

    const avgWait = n > 0 ? (totalWait / n).toFixed(2) : '0.00';
    const avgTat = n > 0 ? (totalTat / n).toFixed(2) : '0.00';
    const avgResp = n > 0 ? (totalResp / n).toFixed(2) : '0.00';
    const cpuUtil = engine.clock > 0 ? ((totalBusy / engine.clock) * 100).toFixed(1) : '100.0';
    const throughput = engine.clock > 0 ? (engine.processes.filter(p => p.state === 'TERMINATED').length / engine.clock).toFixed(2) : '0.00';

    document.getElementById('stat-avg-wait').innerText = avgWait;
    document.getElementById('stat-avg-tat').innerText = avgTat;
    document.getElementById('stat-avg-resp').innerText = avgResp;
    document.getElementById('stat-cpu-util').innerText = `${cpuUtil}%`;
    document.getElementById('stat-throughput').innerText = `${throughput} / tick`;
    document.getElementById('stat-context-switches').innerText = engine.contextSwitches;

    // 9. Gantt Chart Timeline
    renderGanttChart();

    // 10. Event Logs
    const logContainer = document.getElementById('event-log-container');
    logContainer.innerHTML = engine.eventLogs.map(log => `
        <div class="log-entry-card entry-${log.type}">
            <div class="log-entry-time">[t = ${log.time}]</div>
            <div class="log-entry-header">${log.msg}</div>
            <div class="log-entry-desc">${log.explanation}</div>
        </div>
    `).join('');
}

// Render Clean State Diagram (SVG)
function renderStateDiagram() {
    const states = ['NEW', 'READY', 'RUNNING', 'WAITING', 'TERMINATED'];
    let stateCounts = {};

    states.forEach(st => {
        const inState = engine.processes.filter(p => p.state === st);
        stateCounts[st] = inState.length;

        // Count Text
        const countText = document.getElementById(`svg-count-${st.toLowerCase()}`);
        if (countText) countText.textContent = inState.length;

        // Process Chips (Max 3, then +N)
        const chipsGroup = document.getElementById(`svg-chips-${st.toLowerCase()}`);
        if (chipsGroup) {
            chipsGroup.innerHTML = '';
            const maxVisible = 3;
            const displayed = inState.slice(0, maxVisible);
            const remainingCount = inState.length - maxVisible;

            // Compute positions inside node box
            let startX = 0, startY = 0;
            if (st === 'NEW') { startX = 35; startY = 112; }
            else if (st === 'READY') { startX = 310; startY = 112; }
            else if (st === 'RUNNING') { startX = 610; startY = 112; }
            else if (st === 'TERMINATED') { startX = 905; startY = 112; }
            else if (st === 'WAITING') { startX = 460; startY = 352; }

            displayed.forEach((p, idx) => {
                const chipX = startX + idx * 46;
                const rect = document.createElementNS('http://www.w3.org/2000/svg', 'rect');
                rect.setAttribute('class', 'svg-chip-pill');
                rect.setAttribute('x', chipX);
                rect.setAttribute('y', startY);
                rect.setAttribute('width', 40);
                rect.setAttribute('height', 18);
                rect.setAttribute('fill', p.color);

                const text = document.createElementNS('http://www.w3.org/2000/svg', 'text');
                text.setAttribute('class', 'svg-chip-text');
                text.setAttribute('x', chipX + 20);
                text.setAttribute('y', startY + 12.5);
                text.setAttribute('fill', '#ffffff');
                text.textContent = p.name;

                chipsGroup.appendChild(rect);
                chipsGroup.appendChild(text);
            });

            if (remainingCount > 0) {
                const moreX = startX + 2 * 46 + 46;
                const moreText = document.createElementNS('http://www.w3.org/2000/svg', 'text');
                moreText.setAttribute('class', 'svg-chip-text');
                moreText.setAttribute('x', moreX + 10);
                moreText.setAttribute('y', startY + 13);
                moreText.setAttribute('fill', 'var(--ink)');
                moreText.textContent = `+${remainingCount}`;
                chipsGroup.appendChild(moreText);
            }
        }
    });

    // Update Accessibility aria-label on SVG
    const svgEl = document.getElementById('state-diagram-svg');
    if (svgEl) {
        svgEl.setAttribute('aria-label', `Process state machine diagram: NEW: ${stateCounts.NEW}, READY: ${stateCounts.READY}, RUNNING: ${stateCounts.RUNNING}, WAITING: ${stateCounts.WAITING}, TERMINATED: ${stateCounts.TERMINATED}`);
    }

    // Highlight Edge for Latest Transition & Trigger Traveling Pulse Dot
    const edgePaths = [
        { id: 'path-new-ready', from: 'NEW', to: 'READY' },
        { id: 'path-ready-running', from: 'READY', to: 'RUNNING' },
        { id: 'path-running-ready', from: 'RUNNING', to: 'READY' },
        { id: 'path-running-terminated', from: 'RUNNING', to: 'TERMINATED' },
        { id: 'path-running-waiting', from: 'RUNNING', to: 'WAITING' },
        { id: 'path-waiting-ready', from: 'WAITING', to: 'READY' }
    ];

    edgePaths.forEach(ep => {
        const el = document.getElementById(ep.id);
        if (el) {
            el.classList.remove('edge-active');
            el.setAttribute('marker-end', 'url(#arrow-default)');
        }
    });

    const bannerText = document.getElementById('live-banner-text');
    if (engine.lastTransition) {
        const { from, to, name, reason, explanation } = engine.lastTransition;
        bannerText.innerHTML = `<strong>${name}:</strong> ${from} &rarr; ${to} &bull; <em>${reason}</em>. ${explanation}`;

        const activeEdge = edgePaths.find(ep => ep.from === from && ep.to === to);
        if (activeEdge) {
            const activePathEl = document.getElementById(activeEdge.id);
            if (activePathEl) {
                activePathEl.classList.add('edge-active');
                activePathEl.setAttribute('marker-end', 'url(#arrow-active)');
                triggerTravelingDot(activePathEl);
            }
        }
    } else {
        bannerText.innerText = 'Kernel initialized. Ready to execute processes.';
    }
}

// Traveling Pulse Dot Animation on SVG Path
function triggerTravelingDot(pathEl) {
    const dot = document.getElementById('svg-traveling-dot');
    if (!dot || !pathEl) return;

    try {
        const totalLen = pathEl.getTotalLength();
        dot.style.display = 'block';

        let startTime = performance.now();
        const duration = 750; // 0.75 seconds

        function animateDot(now) {
            const elapsed = now - startTime;
            const progress = Math.min(1, elapsed / duration);
            const point = pathEl.getPointAtLength(progress * totalLen);

            dot.setAttribute('cx', point.x);
            dot.setAttribute('cy', point.y);

            if (progress < 1) {
                requestAnimationFrame(animateDot);
            } else {
                setTimeout(() => {
                    dot.style.display = 'none';
                }, 100);
            }
        }
        requestAnimationFrame(animateDot);
    } catch (e) {
        // Fallback gracefully if getTotalLength is unavailable
        dot.style.display = 'none';
    }
}

// Node Click Handler (Shows Legal Transitions under diagram)
window.handleNodeClick = function(state) {
    const bar = document.getElementById('legal-transitions-bar');
    if (!bar) return;

    const descriptions = {
        'NEW': '💡 <strong>NEW State:</strong> Process created but not yet admitted. <em>Legal moves:</em> &rarr; <strong>READY</strong> (Admitted by long-term scheduler). All other jumps rejected.',
        'READY': '💡 <strong>READY State:</strong> Process resides in main memory awaiting CPU allocation. <em>Legal moves:</em> &rarr; <strong>RUNNING</strong> (Dispatched by CPU scheduler).',
        'RUNNING': '💡 <strong>RUNNING State:</strong> Instructions executing on CPU core. <em>Legal moves:</em> &rarr; <strong>READY</strong> (Preempted), &rarr; <strong>WAITING</strong> (I/O block), &rarr; <strong>TERMINATED</strong> (Exit / Complete).',
        'WAITING': '💡 <strong>WAITING State:</strong> Process blocked on I/O or event. <em>Legal moves:</em> &rarr; <strong>READY</strong> (I/O completed wake-up). Cannot jump directly to RUNNING.',
        'TERMINATED': '💡 <strong>TERMINATED State:</strong> Process finished and memory deallocated. <em>Final state:</em> No transitions permitted out of TERMINATED.'
    };

    bar.innerHTML = descriptions[state] || descriptions['READY'];
};

// Render Gantt Chart
function renderGanttChart() {
    const barsContainer = document.getElementById('gantt-bars');
    const ticksContainer = document.getElementById('gantt-ticks');

    if (engine.timeline.length === 0) {
        barsContainer.innerHTML = '<div class="gantt-slice-item" style="background:#f1f5f9;color:var(--ink-muted);flex:1;">No CPU execution slices recorded yet</div>';
        ticksContainer.innerHTML = '<div style="flex:1;">0</div>';
        return;
    }

    const totalTime = Math.max(1, engine.clock);

    barsContainer.innerHTML = engine.timeline.map(slice => {
        const duration = slice.end - slice.start;
        const widthPct = ((duration / totalTime) * 100).toFixed(2);
        return `
            <div class="gantt-slice-item" style="background:${slice.color};width:${widthPct}%;" title="${slice.name} [t=${slice.start} -> ${slice.end}]">
                ${slice.name}
            </div>
        `;
    }).join('');

    let ticksHtml = `<div style="width:0px;text-align:left;">0</div>`;
    engine.timeline.forEach(slice => {
        const duration = slice.end - slice.start;
        const widthPct = ((duration / totalTime) * 100).toFixed(2);
        ticksHtml += `<div style="width:${widthPct}%;text-align:right;">${slice.end}</div>`;
    });
    ticksContainer.innerHTML = ticksHtml;
}

// Modal Inspector
window.openPcbModal = function(pid) {
    const p = engine.processes.find(x => x.pid === pid);
    if (!p) return;

    document.getElementById('modal-pcb-title').innerText = `PCB Inspector: ${p.name} (PID ${p.pid})`;
    const modalBody = document.getElementById('modal-pcb-body');

    let ioInfo = 'None (Pure CPU-bound)';
    if (p.ioAfter > 0 && p.ioTime > 0) {
        if (p.state === 'WAITING') {
            const left = Math.max(0, p.ioDoneTime - engine.clock);
            ioInfo = `Blocked in WAITING (${left}t left on I/O)`;
        } else if (p.ioTriggered) {
            ioInfo = `I/O Complete (${p.totalIoTime}t total)`;
        } else {
            ioInfo = `Requests ${p.ioTime}t I/O after ${p.ioAfter} CPU units`;
        }
    }

    modalBody.innerHTML = `
        <div style="display:flex;flex-direction:column;gap:0.75rem;font-size:0.88rem;">
            <div style="background:#ffffff;padding:0.85rem;border-radius:10px;border:var(--border-thin);">
                <h4 style="color:var(--ink);margin-bottom:0.4rem;font-family:var(--font-heading);font-weight:800;">Kernel Metadata</h4>
                <div><strong>PID:</strong> ${p.pid}</div>
                <div><strong>Name:</strong> ${p.name}</div>
                <div><strong>Current State:</strong> <span class="badge-state ${p.state}">${p.state}</span></div>
                <div><strong>Priority:</strong> ${p.priority} (1 = High Priority)</div>
            </div>

            <div style="background:#ffffff;padding:0.85rem;border-radius:10px;border:var(--border-thin);">
                <h4 style="color:var(--orange);margin-bottom:0.4rem;font-family:var(--font-heading);font-weight:800;">CPU Context (Registers)</h4>
                <div><strong>Program Counter (PC):</strong> 0x${p.pc.toString(16).toUpperCase().padStart(4, '0')} (${p.pc})</div>
                <div><strong>Accumulator (AX):</strong> 0x${p.ax.toString(16).toUpperCase().padStart(4, '0')}</div>
                <div><strong>Base (BX):</strong> 0x${p.bx.toString(16).toUpperCase().padStart(4, '0')}</div>
                <div><strong>Counter (CX):</strong> 0x${p.cx.toString(16).toUpperCase().padStart(4, '0')}</div>
            </div>

            <div style="background:#ffffff;padding:0.85rem;border-radius:10px;border:var(--border-thin);">
                <h4 style="color:var(--state-running);margin-bottom:0.4rem;font-family:var(--font-heading);font-weight:800;">Execution Timings</h4>
                <div><strong>Arrival:</strong> ${p.arrival} ticks</div>
                <div><strong>CPU Burst:</strong> ${p.burst} units</div>
                <div><strong>CPU Used:</strong> ${p.cpuUsed} units</div>
                <div><strong>Remaining:</strong> ${p.remaining} units</div>
                <div><strong>I/O Status:</strong> ${ioInfo}</div>
                <div><strong>Transitions:</strong> ${p.transitionCount} moves</div>
            </div>
        </div>
    `;

    document.getElementById('pcb-modal').classList.add('active');
};

// Event Listeners & Initialization
document.addEventListener('DOMContentLoaded', () => {
    // 1. Initial Load: Scenario 5 (Mixed CPU/I/O Workload)
    engine.loadScenario(5);
    updateUI();

    // 2. Play / Pause
    document.getElementById('btn-play-pause').addEventListener('click', () => {
        if (engine.running) {
            engine.stop();
        } else {
            engine.start();
        }
        updateUI();
    });

    // 3. Step Tick
    document.getElementById('btn-step').addEventListener('click', () => {
        engine.stop();
        engine.step();
        updateUI();
    });

    // 4. Run All to Completion
    document.getElementById('btn-run-all').addEventListener('click', () => {
        engine.stop();
        let guard = 0;
        while (!engine.isCompleted() && guard++ < 2000) {
            engine.step();
        }
        updateUI();
    });

    // 5. Reset
    document.getElementById('btn-reset').addEventListener('click', () => {
        engine.reset();
        updateUI();
    });

    // 6. Scenario Preset Change
    document.getElementById('scenario-select').addEventListener('change', (e) => {
        const val = e.target.value;
        if (val !== 'custom') {
            engine.loadScenario(parseInt(val, 10));
            updateUI();
        }
    });

    // 7. Algorithm Change
    document.getElementById('algo-select').addEventListener('change', (e) => {
        engine.algorithm = e.target.value;
        const qWrap = document.getElementById('quantum-wrap');
        qWrap.style.display = (engine.algorithm === 'rr') ? 'flex' : 'none';
        engine.reset();
        updateUI();
    });

    // 8. Quantum Input
    document.getElementById('quantum-input').addEventListener('input', (e) => {
        const val = parseInt(e.target.value, 10);
        if (val >= 1) {
            engine.quantum = val;
            engine.reset();
            updateUI();
        }
    });

    // 9. Speed Slider
    document.getElementById('speed-slider').addEventListener('input', (e) => {
        const val = parseInt(e.target.value, 10);
        const speeds = [2000, 1500, 1000, 500, 200];
        const labels = ['0.5x', '0.75x', '1.0x', '2.0x', '5.0x'];
        engine.speed = speeds[val - 1];
        document.getElementById('speed-label').innerText = labels[val - 1];
        if (engine.running) {
            engine.stop();
            engine.start();
        }
    });

    // 10. Manual Transition Tester
    document.getElementById('btn-manual-transition').addEventListener('click', () => {
        const pid = parseInt(document.getElementById('manual-pid-select').value, 10);
        const targetState = document.getElementById('manual-target-state').value;
        const p = engine.processes.find(x => x.pid === pid);
        if (p) {
            engine.changeState(p, targetState, 'Manual Transition');
            updateUI();
        }
    });

    // 11. Modal Close Handlers
    document.getElementById('modal-close-btn').addEventListener('click', () => {
        document.getElementById('pcb-modal').classList.remove('active');
    });

    document.getElementById('pcb-modal').addEventListener('click', (e) => {
        if (e.target.id === 'pcb-modal') {
            document.getElementById('pcb-modal').classList.remove('active');
        }
    });

    // 12. Add Process Dialog
    document.getElementById('btn-add-process').addEventListener('click', () => {
        document.getElementById('add-process-modal').classList.add('active');
    });

    document.getElementById('add-modal-close-btn').addEventListener('click', () => {
        document.getElementById('add-process-modal').classList.remove('active');
    });

    document.getElementById('btn-cancel-add').addEventListener('click', () => {
        document.getElementById('add-process-modal').classList.remove('active');
    });

    document.getElementById('add-process-form').addEventListener('submit', (e) => {
        e.preventDefault();
        const pid = parseInt(document.getElementById('input-pid').value, 10);
        const name = document.getElementById('input-name').value.trim();
        const arrival = parseInt(document.getElementById('input-arrival').value, 10);
        const burst = parseInt(document.getElementById('input-burst').value, 10);
        const priority = parseInt(document.getElementById('input-priority').value, 10);
        const ioAfter = parseInt(document.getElementById('input-io-after').value, 10);
        const ioTime = parseInt(document.getElementById('input-io-time').value, 10);

        if (engine.processes.some(p => p.pid === pid)) {
            alert(`PID ${pid} already exists. PIDs must be unique.`);
            return;
        }

        engine.processes.push({
            pid, name, arrival, burst, priority, ioAfter, ioTime,
            state: 'NEW',
            remaining: burst,
            cpuUsed: 0,
            cpuRunBeforeIo: 0,
            ioTriggered: false,
            ioDoneTime: -1,
            totalIoTime: 0,
            completionTime: 0,
            waitingTime: 0,
            turnaroundTime: 0,
            responseTime: -1,
            transitionCount: 0,
            pc: 100,
            color: PROCESS_COLORS[engine.processes.length % PROCESS_COLORS.length],
            ax: ((pid * 17 + 0x10) & 0xFFFF),
            bx: ((priority * 31 + 0x20) & 0xFFFF),
            cx: ((burst * 7 + 0x30) & 0xFFFF)
        });

        document.getElementById('scenario-select').value = 'custom';
        document.getElementById('add-process-modal').classList.remove('active');
        engine.reset();
        updateUI();
    });

    // 13. Clear Log
    document.getElementById('btn-clear-log').addEventListener('click', () => {
        engine.eventLogs = [];
        updateUI();
    });
});
