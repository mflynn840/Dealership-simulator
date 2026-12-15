"use strict";

const STORAGE_KEY = "enterprise-county-production-dashboard-v1";
const PLAYER_FACING_SECTIONS = new Set(["D", "E", "F", "G", "H", "I", "J", "K", "L", "N"]);
const STATUS_VALUES = ["Not started", "In progress", "Blocked", "Awaiting human review", "Complete"];

const elements = {
  checklistFile: document.querySelector("#checklist-file"),
  stateFile: document.querySelector("#state-file"),
  emptyState: document.querySelector("#empty-state"),
  dashboard: document.querySelector("#dashboard"),
  summary: document.querySelector("#summary"),
  sectionFilter: document.querySelector("#section-filter"),
  statusFilter: document.querySelector("#status-filter"),
  filter: document.querySelector("#filter"),
  packageCount: document.querySelector("#package-count"),
  packageList: document.querySelector("#package-list"),
  packageDetail: document.querySelector("#package-detail"),
  exportState: document.querySelector("#export-state"),
  clearState: document.querySelector("#clear-state"),
  copyHandoff: document.querySelector("#copy-handoff"),
  metricTemplate: document.querySelector("#metric-template")
};

let checklist = null;
let selectedPackageId = null;
let state = loadState();

function blankState() {
  return { version: 1, checklist: null, tasks: {}, packages: {} };
}

function loadState() {
  try {
    return { ...blankState(), ...JSON.parse(localStorage.getItem(STORAGE_KEY) || "null") };
  } catch {
    return blankState();
  }
}

function saveState() {
  localStorage.setItem(STORAGE_KEY, JSON.stringify(state));
}

function escapeHtml(value) {
  return String(value).replace(/[&<>'"]/g, character => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", "'": "&#39;", '"': "&quot;" })[character]);
}

function parseChecklist(markdown) {
  const sections = new Map();
  const packages = [];
  let currentSection = "Unassigned";
  let currentPackage = null;

  markdown.split(/\r?\n/).forEach((line, index) => {
    const sectionMatch = line.match(/^## (Section \d+ — .+)$/);
    if (sectionMatch) {
      currentSection = sectionMatch[1];
      return;
    }
    const packageMatch = line.match(/^#### ([A-O]\d{3}) — (.+)$/);
    if (packageMatch) {
      currentPackage = { id: packageMatch[1], title: packageMatch[2], section: currentSection, line: index + 1, tasks: [] };
      packages.push(currentPackage);
      sections.set(currentSection, true);
      return;
    }
    const taskMatch = line.match(/^- \[([ xX])\] ([A-O]\d{3}\.\d{2}) (.+)$/);
    if (taskMatch && currentPackage) {
      currentPackage.tasks.push({ id: taskMatch[2], text: taskMatch[3], checkedInSource: taskMatch[1].toLowerCase() === "x", line: index + 1 });
    }
  });

  if (!packages.length) throw new Error("No checklist packages were found. Load the canonical master checklist Markdown file.");
  const invalidPackages = packages.filter(item => item.tasks.length !== 40);
  if (invalidPackages.length) throw new Error(`Expected forty tasks per package; ${invalidPackages.map(item => item.id).join(", ")} did not match.`);
  return { packages, sections: [...sections.keys()] };
}

function packageMeta(packageItem) {
  const requiresHumanReview = PLAYER_FACING_SECTIONS.has(packageItem.id[0]);
  if (!state.packages[packageItem.id]) {
    state.packages[packageItem.id] = {
      status: "Not started",
      owner: "",
      blocker: "",
      evidence: "",
      sourceRevision: "",
      requiresArtReview: requiresHumanReview,
      requiresAudioReview: requiresHumanReview,
      artReviewer: "",
      artVerdict: "Pending",
      audioReviewer: "",
      audioVerdict: "Pending",
      reviewNotes: ""
    };
  }
  const meta = state.packages[packageItem.id];
  if (requiresHumanReview) {
    meta.requiresArtReview = true;
    meta.requiresAudioReview = true;
  }
  return meta;
}

function taskIsDone(task) {
  return Boolean(state.tasks[task.id] ?? task.checkedInSource);
}

function packageProgress(packageItem) {
  const completed = packageItem.tasks.filter(taskIsDone).length;
  return { completed, total: packageItem.tasks.length, percent: Math.round((completed / packageItem.tasks.length) * 100) };
}

function completionProblems(packageItem) {
  const meta = packageMeta(packageItem);
  const progress = packageProgress(packageItem);
  const problems = [];
  if (progress.completed !== progress.total) problems.push(`${progress.total - progress.completed} checklist task(s) remain`);
  if (!meta.evidence.trim()) problems.push("evidence path or manifest is missing");
  if (meta.requiresArtReview && (!meta.artReviewer.trim() || meta.artVerdict !== "Pass")) problems.push("passing human art review is missing");
  if (meta.requiresAudioReview && (!meta.audioReviewer.trim() || meta.audioVerdict !== "Pass")) problems.push("passing human audio review is missing");
  return problems;
}

function statusClass(status) {
  if (status === "Complete") return "complete";
  if (status === "Blocked") return "blocked";
  if (status === "Awaiting human review") return "review";
  return "";
}

function renderSummary() {
  const packages = checklist.packages;
  const taskTotal = packages.reduce((sum, item) => sum + item.tasks.length, 0);
  const taskCompleted = packages.reduce((sum, item) => sum + packageProgress(item).completed, 0);
  const blocked = packages.filter(item => packageMeta(item).status === "Blocked").length;
  const waiting = packages.filter(item => packageMeta(item).status === "Awaiting human review").length;
  const completionReady = packages.filter(item => !completionProblems(item).length).length;
  const metrics = [
    ["Atomic tasks", `${taskCompleted} / ${taskTotal}`, "Only mark after real evidence"],
    ["Work packages", String(packages.length), `${completionReady} evidence-complete`],
    ["Blocked", `${blocked}`, "Record exact blocker and recovery"],
    ["Human review", `${waiting}`, "Awaiting art/audio verdict"],
    ["Selected source", state.checklist?.name || "Unknown", "Parsed locally"],
  ];
  elements.summary.replaceChildren();
  metrics.forEach(([label, value, note]) => {
    const node = elements.metricTemplate.content.cloneNode(true);
    node.querySelector(".metric-label").textContent = label;
    node.querySelector(".metric-value").textContent = value;
    node.querySelector(".metric-note").textContent = note;
    elements.summary.append(node);
  });
}

function renderSectionFilter() {
  const saved = elements.sectionFilter.value;
  elements.sectionFilter.replaceChildren(new Option("All sections", ""));
  checklist.sections.forEach(section => elements.sectionFilter.add(new Option(section, section)));
  elements.sectionFilter.value = saved;
}

function filteredPackages() {
  const query = elements.filter.value.trim().toLowerCase();
  const selectedSection = elements.sectionFilter.value;
  const selectedStatus = elements.statusFilter.value;
  return checklist.packages.filter(item => {
    const meta = packageMeta(item);
    const searchable = `${item.id} ${item.title} ${item.section} ${item.tasks.map(task => task.text).join(" ")}`.toLowerCase();
    return (!query || searchable.includes(query)) && (!selectedSection || item.section === selectedSection) && (!selectedStatus || meta.status === selectedStatus);
  });
}

function renderPackageList() {
  const packages = filteredPackages();
  elements.packageCount.textContent = `${packages.length} shown`;
  elements.packageList.replaceChildren();
  packages.forEach(item => {
    const meta = packageMeta(item);
    const progress = packageProgress(item);
    const button = document.createElement("button");
    button.className = `package-card ${item.id === selectedPackageId ? "selected" : ""}`;
    button.type = "button";
    button.setAttribute("role", "option");
    button.setAttribute("aria-selected", String(item.id === selectedPackageId));
    button.innerHTML = `
      <span class="package-card-top"><span class="package-code">${item.id}</span><span class="badge ${statusClass(meta.status)}">${escapeHtml(meta.status)}</span></span>
      <span class="package-title">${escapeHtml(item.title)}</span>
      <span class="progress-line"><span>${progress.completed}/${progress.total} tasks</span><span class="progress-track"><span class="progress-fill" style="width:${progress.percent}%"></span></span></span>`;
    button.addEventListener("click", () => { selectedPackageId = item.id; render(); });
    elements.packageList.append(button);
  });
}

function statusOptions(selected) {
  return STATUS_VALUES.map(value => `<option${value === selected ? " selected" : ""}>${value}</option>`).join("");
}

function reviewOptions(selected) {
  return ["Pending", "Pass", "Fail", "Conditional"].map(value => `<option${value === selected ? " selected" : ""}>${value}</option>`).join("");
}

function renderDetail() {
  const packageItem = checklist.packages.find(item => item.id === selectedPackageId);
  if (!packageItem) {
    elements.packageDetail.innerHTML = '<p class="muted">Select a package to inspect its forty atomic tasks and evidence gate.</p>';
    return;
  }
  const meta = packageMeta(packageItem);
  const progress = packageProgress(packageItem);
  const problems = completionProblems(packageItem);
  const gateClass = problems.length ? "bad" : "good";
  const gateText = problems.length ? `Cannot complete: ${problems.join("; ")}.` : "All required dashboard completion gates are present.";
  const taskRows = packageItem.tasks.map(task => `<label class="task ${taskIsDone(task) ? "done" : ""}"><input type="checkbox" data-task-id="${task.id}" ${taskIsDone(task) ? "checked" : ""}><span><span class="task-id">${task.id}</span> ${escapeHtml(task.text)}</span></label>`).join("");
  const artDisabled = meta.requiresArtReview ? "" : "disabled";
  const audioDisabled = meta.requiresAudioReview ? "" : "disabled";
  const artPolicy = meta.requiresArtReview ? "Required by player-facing package policy" : "Not required for this package";
  const audioPolicy = meta.requiresAudioReview ? "Required by player-facing package policy" : "Not required for this package";

  elements.packageDetail.innerHTML = `
    <div class="detail-header">
      <p>${escapeHtml(packageItem.section)}</p>
      <h2><span class="package-code">${packageItem.id}</span> — ${escapeHtml(packageItem.title)}</h2>
      <p>${progress.completed} of ${progress.total} atomic tasks checked in this local review state.</p>
      <div id="completion-gate" class="gate-result ${gateClass}">${escapeHtml(gateText)}</div>
    </div>
    <div class="metadata-grid">
      <label>Status<select id="package-status">${statusOptions(meta.status)}</select></label>
      <label>Accountable owner<input id="package-owner" value="${escapeHtml(meta.owner)}" placeholder="Name or team"></label>
      <label>Source revision<input id="package-revision" value="${escapeHtml(meta.sourceRevision)}" placeholder="Git SHA"></label>
      <label class="full">Evidence manifest/path<input id="package-evidence" value="${escapeHtml(meta.evidence)}" placeholder="evidence://... or checked-in manifest path"></label>
      <label class="full">Exact blocker / recovery plan<textarea id="package-blocker" placeholder="Required for Blocked status">${escapeHtml(meta.blocker)}</textarea></label>
    </div>
    <section class="review-grid">
      <h3>Required human approvals</h3>
      <p class="muted">Art review: ${artPolicy}</p>
      <p class="muted">Audio review: ${audioPolicy}</p>
      <label>Art reviewer<input id="art-reviewer" value="${escapeHtml(meta.artReviewer)}" ${artDisabled} placeholder="Named human reviewer"></label>
      <label>Art verdict<select id="art-verdict" ${artDisabled}>${reviewOptions(meta.artVerdict)}</select></label>
      <label>Audio reviewer<input id="audio-reviewer" value="${escapeHtml(meta.audioReviewer)}" ${audioDisabled} placeholder="Named human reviewer"></label>
      <label>Audio verdict<select id="audio-verdict" ${audioDisabled}>${reviewOptions(meta.audioVerdict)}</select></label>
      <label class="full">Review notes and evidence-frame verdict<textarea id="review-notes" placeholder="What was reviewed, what passed/failed, and required follow-up">${escapeHtml(meta.reviewNotes)}</textarea></label>
    </section>
    <div class="detail-actions"><button id="save-package" class="button primary">Save package evidence</button><button id="copy-package-handoff" class="button">Copy package handoff</button></div>
    <p id="status-message" class="status-message"></p>
    <div class="tasks-heading"><h3>Atomic checklist tasks</h3><span class="muted">Change Markdown separately after evidence is accepted.</span></div>
    <div class="task-list">${taskRows}</div>`;

  elements.packageDetail.querySelectorAll("[data-task-id]").forEach(input => input.addEventListener("change", event => {
    state.tasks[event.target.dataset.taskId] = event.target.checked;
    saveState();
    event.target.closest(".task").classList.toggle("done", event.target.checked);
    updateCompletionGate(packageItem);
    renderSummary();
    renderPackageList();
  }));
  elements.packageDetail.querySelector("#save-package").addEventListener("click", savePackageFromForm);
  elements.packageDetail.querySelector("#copy-package-handoff").addEventListener("click", copySelectedHandoff);
}

function updateCompletionGate(packageItem) {
  const gate = elements.packageDetail.querySelector("#completion-gate");
  if (!gate) return;
  const problems = completionProblems(packageItem);
  gate.className = `gate-result ${problems.length ? "bad" : "good"}`;
  gate.textContent = problems.length
    ? `Cannot complete: ${problems.join("; ")}.`
    : "All required dashboard completion gates are present.";
}

function savePackageFromForm() {
  const packageItem = checklist.packages.find(item => item.id === selectedPackageId);
  const meta = packageMeta(packageItem);
  meta.status = elements.packageDetail.querySelector("#package-status").value;
  meta.owner = elements.packageDetail.querySelector("#package-owner").value.trim();
  meta.sourceRevision = elements.packageDetail.querySelector("#package-revision").value.trim();
  meta.evidence = elements.packageDetail.querySelector("#package-evidence").value.trim();
  meta.blocker = elements.packageDetail.querySelector("#package-blocker").value.trim();
  meta.artReviewer = elements.packageDetail.querySelector("#art-reviewer").value.trim();
  meta.artVerdict = elements.packageDetail.querySelector("#art-verdict").value;
  meta.audioReviewer = elements.packageDetail.querySelector("#audio-reviewer").value.trim();
  meta.audioVerdict = elements.packageDetail.querySelector("#audio-verdict").value;
  meta.reviewNotes = elements.packageDetail.querySelector("#review-notes").value.trim();

  const message = elements.packageDetail.querySelector("#status-message");
  if (meta.status === "Blocked" && !meta.blocker) {
    message.textContent = "Blocked packages require an exact blocker and recovery plan.";
    return;
  }
  if (meta.status === "Complete") {
    const problems = completionProblems(packageItem);
    if (problems.length) {
      meta.status = "In progress";
      message.textContent = `Completion rejected: ${problems.join("; ")}. Status reset to In progress.`;
      saveState();
      render();
      return;
    }
  }
  saveState();
  message.textContent = "Saved locally. Export review state and update source evidence/Markdown only after the real proof is accepted.";
  renderSummary();
  renderPackageList();
}

function handoffText(packageItem) {
  if (!packageItem) return "Load the master checklist, then select a package before copying a handoff.";
  const meta = packageMeta(packageItem);
  const remaining = packageItem.tasks.filter(task => !taskIsDone(task));
  return [
    `Enterprise County work package: ${packageItem.id} — ${packageItem.title}`,
    `Section: ${packageItem.section}`,
    `Status: ${meta.status}`,
    `Owner: ${meta.owner || "unassigned"}`,
    `Blocker: ${meta.blocker || "none recorded"}`,
    `Evidence: ${meta.evidence || "not recorded"}`,
    "Execution rule: complete the next unchecked task with real source/test/video evidence. Do not mark completion without the required human reviews.",
    "Remaining tasks:",
    ...remaining.map(task => `- [ ] ${task.id} ${task.text}`)
  ].join("\n");
}

async function copyText(text) {
  try {
    await navigator.clipboard.writeText(text);
    alert("Copied to clipboard.");
  } catch {
    window.prompt("Copy this handoff text:", text);
  }
}

function copySelectedHandoff() {
  copyText(handoffText(checklist?.packages.find(item => item.id === selectedPackageId)));
}

function exportState() {
  const payload = {
    ...state,
    exportedAtUtc: new Date().toISOString(),
    dashboard: "Enterprise County Production Readiness Dashboard",
    note: "Import this file locally. It is evidence-tracking metadata, not authoritative source completion."
  };
  const blob = new Blob([JSON.stringify(payload, null, 2)], { type: "application/json" });
  const link = document.createElement("a");
  link.href = URL.createObjectURL(blob);
  link.download = "enterprise-county-production-review-state.json";
  link.click();
  URL.revokeObjectURL(link.href);
}

function render() {
  if (!checklist) return;
  renderSummary();
  renderPackageList();
  renderDetail();
}

async function loadChecklistFile(file) {
  try {
    checklist = parseChecklist(await file.text());
    checklist.packages.forEach(packageMeta);
    state.checklist = { name: file.name, packageCount: checklist.packages.length, taskCount: checklist.packages.reduce((sum, item) => sum + item.tasks.length, 0), loadedAtUtc: new Date().toISOString() };
    selectedPackageId = checklist.packages[0].id;
    saveState();
    elements.emptyState.hidden = true;
    elements.dashboard.hidden = false;
    renderSectionFilter();
    render();
  } catch (error) {
    alert(error.message);
  }
}

async function importStateFile(file) {
  try {
    const imported = JSON.parse(await file.text());
    if (!imported || typeof imported !== "object" || !imported.packages || !imported.tasks) throw new Error("The selected file is not a dashboard review-state export.");
    state = { ...blankState(), ...imported, packages: imported.packages, tasks: imported.tasks };
    saveState();
    alert("Review state imported. Load the canonical checklist again to validate and render it.");
  } catch (error) {
    alert(error.message);
  }
}

elements.checklistFile.addEventListener("change", event => event.target.files[0] && loadChecklistFile(event.target.files[0]));
elements.stateFile.addEventListener("change", event => event.target.files[0] && importStateFile(event.target.files[0]));
elements.exportState.addEventListener("click", exportState);
elements.copyHandoff.addEventListener("click", copySelectedHandoff);
elements.clearState.addEventListener("click", () => {
  if (window.confirm("Clear all locally stored package statuses, evidence paths, reviewers, and task checks? Export first if you need a backup.")) {
    localStorage.removeItem(STORAGE_KEY);
    state = blankState();
    checklist = null;
    selectedPackageId = null;
    elements.dashboard.hidden = true;
    elements.emptyState.hidden = false;
  }
});
[elements.filter, elements.sectionFilter, elements.statusFilter].forEach(input => input.addEventListener("input", renderPackageList));

if (state.checklist) {
  elements.emptyState.innerHTML = `<h2>Reload the canonical checklist</h2><p>Stored review state for <code>${escapeHtml(state.checklist.name)}</code> is available locally. Load the current Markdown checklist to validate package IDs and continue.</p>`;
}
