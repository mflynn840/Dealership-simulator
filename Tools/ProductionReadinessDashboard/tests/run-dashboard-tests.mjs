import { chromium } from "@playwright/test";
import { createServer } from "node:http";
import { readFile, stat } from "node:fs/promises";
import { existsSync } from "node:fs";
import { extname, join, normalize, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const testDirectory = fileURLToPath(new URL(".", import.meta.url));
const repositoryRoot = resolve(testDirectory, "../../..");
const dashboardPath = "/Tools/ProductionReadinessDashboard/index.html";
const checklistPath = join(repositoryRoot, "Docs/plan/PRODUCTION_READINESS_MASTER_CHECKLIST.md");
const chromeExecutable = process.env.PLAYWRIGHT_CHROME_PATH || "/usr/bin/google-chrome";
const contentTypes = {
  ".css": "text/css; charset=utf-8",
  ".html": "text/html; charset=utf-8",
  ".js": "text/javascript; charset=utf-8",
  ".json": "application/json; charset=utf-8",
  ".md": "text/markdown; charset=utf-8"
};

function assert(condition, message) {
  if (!condition) throw new Error(message);
}

function startStaticServer() {
  const server = createServer(async (request, response) => {
    try {
      const requestPath = decodeURIComponent(new URL(request.url, "http://127.0.0.1").pathname);
      const requestedFile = requestPath === "/" ? dashboardPath : requestPath;
      const resolvedPath = normalize(resolve(repositoryRoot, `.${requestedFile}`));
      if (!resolvedPath.startsWith(`${repositoryRoot}/`) && resolvedPath !== repositoryRoot) {
        response.writeHead(403).end("Forbidden");
        return;
      }
      const details = await stat(resolvedPath);
      if (!details.isFile()) {
        response.writeHead(404).end("Not found");
        return;
      }
      response.writeHead(200, { "content-type": contentTypes[extname(resolvedPath)] || "application/octet-stream" });
      response.end(await readFile(resolvedPath));
    } catch {
      response.writeHead(404).end("Not found");
    }
  });
  return new Promise(resolveServer => server.listen(0, "127.0.0.1", () => resolveServer(server)));
}

async function checkEveryTask(page) {
  while (await page.locator("[data-task-id]:not(:checked)").count()) {
    await page.locator("[data-task-id]:not(:checked)").first().check();
  }
}

async function selectPackage(page, packageId) {
  const card = page.locator("button.package-card", { hasText: packageId }).first();
  await card.click();
  await page.waitForFunction(id => document.querySelector(".detail-header h2")?.textContent.includes(id), packageId);
}

const server = await startStaticServer();
const serverAddress = server.address();
const dashboardUrl = `http://127.0.0.1:${serverAddress.port}${dashboardPath}`;
let browser;

try {
  assert(existsSync(chromeExecutable), `Chrome executable was not found at ${chromeExecutable}. Set PLAYWRIGHT_CHROME_PATH to a supported Chrome/Chromium binary.`);
  browser = await chromium.launch({
    executablePath: chromeExecutable,
    headless: true,
    args: ["--no-sandbox", "--disable-dev-shm-usage"]
  });
  const context = await browser.newContext({ acceptDownloads: true });
  const page = await context.newPage();
  page.setDefaultTimeout(60000);

  await page.goto(dashboardUrl, { waitUntil: "networkidle" });
  assert(await page.locator("#empty-state").isVisible(), "Dashboard must show the checklist-load state before a Markdown file is selected.");

  await page.setInputFiles("#checklist-file", checklistPath);
  await page.waitForSelector("#dashboard:not([hidden])");
  assert((await page.locator("#summary").innerText()).includes("0 / 10000"), "Dashboard must report all 10,000 checklist tasks after load.");
  assert((await page.locator("#summary").innerText()).includes("250"), "Dashboard must report 250 work packages after load.");

  await selectPackage(page, "A001");
  assert(await page.locator("[data-task-id]").count() === 40, "A001 must render exactly forty atomic tasks.");
  await checkEveryTask(page);
  await page.locator("#package-evidence").fill("evidence://dashboard-harness/A001/accepted-manifest.json");
  await page.locator("#package-status").selectOption("Complete");
  await page.locator("#save-package").click();
  assert(await page.locator("#package-status").inputValue() === "Complete", "A non-player-facing package with tasks and evidence should complete.");

  await selectPackage(page, "D001");
  assert(await page.locator("[data-task-id]").count() === 40, "D001 must render exactly forty atomic tasks.");
  await checkEveryTask(page);
  await page.locator("#package-evidence").fill("evidence://dashboard-harness/D001/accepted-manifest.json");
  await page.locator("#package-status").selectOption("Complete");
  await page.locator("#save-package").click();
  assert(await page.locator("#package-status").inputValue() === "In progress", "Player-facing package completion must be rejected without human art/audio review.");

  await page.locator("#art-reviewer").fill("Harness Art Reviewer");
  await page.locator("#art-verdict").selectOption("Pass");
  await page.locator("#audio-reviewer").fill("Harness Audio Reviewer");
  await page.locator("#audio-verdict").selectOption("Pass");
  await page.locator("#package-status").selectOption("Complete");
  await page.locator("#save-package").click();
  assert(await page.locator("#package-status").inputValue() === "Complete", "Player-facing package should complete after passing human art/audio review and evidence.");

  await page.locator("#filter").fill("animation");
  assert(await page.locator("button.package-card", { hasText: "L009" }).count() === 1, "Text filtering must retain matching animation package L009.");
  await page.locator("#filter").fill("");

  const downloadPromise = page.waitForEvent("download");
  await page.locator("#export-state").click();
  const download = await downloadPromise;
  assert(download.suggestedFilename() === "enterprise-county-production-review-state.json", "Dashboard export must use the documented review-state filename.");

  await page.reload({ waitUntil: "networkidle" });
  await page.setInputFiles("#checklist-file", checklistPath);
  await page.waitForSelector("#dashboard:not([hidden])");
  await selectPackage(page, "D001");
  assert(await page.locator("#package-status").inputValue() === "Complete", "Dashboard must preserve saved review state across page reload.");

  await context.close();
  console.log("PASS: Dashboard browser harness validated checklist load, task counts, completion gates, human review enforcement, filtering, export, and local persistence.");
} finally {
  await browser?.close();
  await new Promise(resolveServer => server.close(resolveServer));
}
