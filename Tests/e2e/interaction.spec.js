const { test, expect } = require('@playwright/test');

test('interaction key does not crash the demo', async ({ page }) => {
  const errors = [];
  page.on('pageerror', (err) => errors.push(String(err)));

  await page.goto('/', { waitUntil: 'domcontentloaded' });
  const canvas = page.locator('canvas').first();
  await expect(canvas).toBeVisible({ timeout: 60_000 });
  await page.waitForTimeout(5000);

  await canvas.click({ position: { x: 100, y: 100 } });

  // Move briefly, then try to interact with the nearest object.
  await page.keyboard.down('w');
  await page.waitForTimeout(1000);
  await page.keyboard.up('w');
  await page.keyboard.press('e');
  await page.waitForTimeout(2000);

  await expect(canvas, 'canvas should still be visible after interaction').toBeVisible();
  expect(errors, `Unexpected page errors: ${errors.join('; ')}`).toHaveLength(0);
});