import os
import re

base = 'Assets/_Project/ScriptableObjects/Vehicles'
tpl = open(os.path.join(base, 'Venture.asset')).read()

vehicles = [
    ['Summit', 'alder_summit', 'Alder', 'Summit', 'SUV', 2, 22000, 27000, 28, 3, 1900, 175, 8.5, 4600, 105, 0, 1, 0.15, 0.35, 0.55, 1.9, 1.7, 4.6],
    ['Metro', 'birch_metro', 'Birch', 'Metro', 'Hatchback', 1, 9500, 12000, 16, 2, 1150, 155, 7.0, 3500, 130, 0, 0, 0.9, 0.6, 0.2, 1.7, 1.4, 3.8],
    ['Ridge', 'cedar_ridge', 'Cedar', 'Ridge', 'Pickup', 2, 26000, 31000, 32, 3, 2200, 170, 8.0, 5000, 95, 0, 1, 0.3, 0.2, 0.15, 2.0, 1.8, 5.2],
    ['Zephyr', 'alder_zephyr', 'Alder', 'Zephyr', 'Sedan', 2, 18000, 22000, 24, 2, 1500, 190, 8.8, 4200, 115, 0, 0, 0.1, 0.1, 0.5, 1.8, 1.4, 4.5],
    ['Terra', 'cedar_terra', 'Cedar', 'Terra', 'SUV', 3, 35000, 43000, 38, 4, 2100, 185, 8.2, 5200, 100, 1, 1, 0.2, 0.5, 0.3, 1.9, 1.7, 4.7],
    ['Volt', 'birch_volt', 'Birch', 'Volt', 'Sedan', 3, 32000, 39000, 35, 4, 1700, 200, 9.2, 4800, 118, 1, 0, 0.6, 0.6, 0.65, 1.8, 1.4, 4.6],
]

for v in vehicles:
    c = tpl
    c = c.replace('m_Name: Venture', 'm_Name: ' + v[0])
    c = c.replace('modelId: alder_venture', 'modelId: ' + v[1])
    c = c.replace('manufacturer: Alder', 'manufacturer: ' + v[2])
    c = c.replace('modelName: Venture', 'modelName: ' + v[3])
    c = c.replace('vehicleClass: Compact', 'vehicleClass: ' + v[4])
    c = c.replace('tier: 1', 'tier: ' + str(v[5]))
    c = c.replace('baseAcquisitionCost: 12000', 'baseAcquisitionCost: ' + str(v[6]))
    c = c.replace('baseMarketValue: 15500', 'baseMarketValue: ' + str(v[7]))
    c = c.replace('carryingCostPerDay: 20', 'carryingCostPerDay: ' + str(v[8]))
    c = c.replace('deliveryDays: 2', 'deliveryDays: ' + str(v[9]))
    c = c.replace('mass: 1400', 'mass: ' + str(v[10]))
    c = c.replace('topSpeedKmh: 165', 'topSpeedKmh: ' + str(v[11]))
    c = c.replace('acceleration: 7.5', 'acceleration: ' + str(v[12]))
    c = c.replace('brakingForce: 4000', 'brakingForce: ' + str(v[13]))
    c = c.replace('steeringResponse: 120', 'steeringResponse: ' + str(v[14]))
    c = c.replace('isElectric: 0', 'isElectric: ' + str(v[15]))
    c = c.replace('isAWD: 0', 'isAWD: ' + str(v[16]))
    c = re.sub(r'defaultPaint: \{[^}]*\}',
               'defaultPaint: {r: %s, g: %s, b: %s, a: 1}' % (v[17], v[18], v[19]), c)
    c = re.sub(r'size: \{[^}]*\}',
               'size: {x: %s, y: %s, z: %s}' % (v[20], v[21], v[22]), c)
    path = os.path.join(base, v[0] + '.asset')
    open(path, 'w').write(c)
    print('wrote', path)