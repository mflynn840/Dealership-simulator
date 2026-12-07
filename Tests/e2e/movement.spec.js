const { test, expect } = require('@playwright/test');

test('player movement keys do not crash the demo', async ({ page }) => {
  const errors = [];
  page.on('pageerror', (err) => errors.push(String(err)));

  await page.goto('/', { waitUntil: 'domcontentloaded' });
  const canvas = page.locator('canvas').first();
  await expect(canvas).toBeVisible({ timeout: 60_000 });
  await page.waitForTimeout(5000);

  // Focus the canvas so Unity receives keyboard input.
  await canvas.click({ position: { x: 100, y: 100 } });

  // Walk around with WASD for two seconds.
  for (const key of ['w', 'a', 's', 'd']) {
    await page.keyboard.down(key);
    await page.waitForTimeout(500);
    await page.keyboard.up(key);
  }

  await expect(canvas, 'canvas should still be visible after movement').toBeVisible();
  expect(errors, `Unexpected page errors: ${errors.join('; ')}`).toHaveLength(0);
});