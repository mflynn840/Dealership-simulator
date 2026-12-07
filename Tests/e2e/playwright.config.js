// Playwright config for the Pine Ridge Motors WebGL demo.
// Serve the WebGL build over HTTP (not file://) and set DEMO_URL, e.g.:
//   DEMO_URL=http://localhost:8080 npx playwright test
const { defineConfig } = require('@playwright/test');

module.exports = defineConfig({
  testDir: '.',
  timeout: 90_000,
  expect: { timeout: 60_000 },
  use: {
    baseURL: process.env.DEMO_URL || 'http://localhost:8080',
    headless: true,
    viewport: { width: 1280, height: 720 },
  },
  reporter: [['list']],
});