# Smartphone and marketplace overhaul

The phone opens from **P** in the county player controller. Keep the existing phone actions available while adding the device, apps, checkout, and fulfillment to that route. Use [UI and UX](UI_UX_DESIGN.md), [item definitions](ITEM_CATALOG.md), [production and logistics](PRODUCTION_LOGISTICS.md), [persistence](PERSISTENCE_DESIGN.md), and [multiplayer](MULTIPLAYER_ARCHITECTURE.md) as the governing subsystem specifications.

## Implementation queue

| Workstream | Existing owner or integration | Acceptance still required |
|---|---|---|
| Device and animation | Player controller, appearance component, retarget animation and vehicle seat handoff | Physical mesh, draw and stow, first person screen with shared app state, hand and finger fit, taps and swipes, walking and seated use, P toggle, view switching and interruption controls, remote third person visibility |
| Phone OS | County phone widget and shared UMG controls | Home, time and date, network and battery presentation, wallpaper, icons and badges, app history, back and home, search, filters, confirmation, settings, controller navigation and resolution review |
| Real estate and business | County parcel and construction systems, business capability and inventory owners | Residential and commercial listings with accurate addresses, costs, rooms, lots, permissions and screenshots. Purchase and enter a property. Acquire and operate every supported business type. |
| Automotive listings | Dealership catalog, title, delivery and vehicle actors | Preserve model, color, seating, cargo, condition, fuel type and compatibility. Verify world delivery, dealer pickup, keys, registration, garages, customization and repair against the selected listings. |
| Personal items | Existing personal containers and inventory adapter | Carry, equip, store, place, consume or install each listed item as appropriate. Add reusable item interaction capabilities and validate capacities. |
| Furnishing | County placement and property authority | Home and Living order, receive, carry, preview, place, rotate, move and store; ownership and collision checks; persistent transforms; functional seating, sleeping and storage. |
| Catalog and photography | Stable IDs and existing catalog definitions; Unreal capture and editor tooling | Shared product data, reusable photography with bounds-based framing, cached native images at import/cook, source hashes and regeneration. Capture real item, property, business and vehicle views. |
| Retail and restocking | Existing BuildMart orders, business inventory and production owners | Specialized live inventory, appropriate category filtering, business stock and recommendations, quotes, scheduling, supplier and order history. Prove orders feed the actual business loops. |
| Checkout and fulfillment | County construction and CountySimCore transactions, SaveGame checkpoints | Validate prices, ownership, funds, capacity, quotes, stock, destinations and retries. Persist fulfillment, pickup and deliveries. Exercise physical collection, save/restart and two independent LAN instances. |
| Production verification | Windows Unreal and Gameplay Video QA SOP | Review device/camera visuals and every listed application. Record a continuous purchase-to-use playthrough plus property, business, vehicle, furniture, supplies, LAN and process restart scenarios. |

## Application inventory

The target home screen includes County Realty, Commercial Exchange, AutoMarket, Home & Living, General Marketplace, Hardware & Tools, Automotive Supply, Sporting & Arms, Business Wholesale, Industrial Supply, Grocery Delivery, County Bank, Business Manager, Property Manager, Vehicle Manager, Orders & Deliveries, Maps, Contacts, Messages, Missions, and Settings. Preserve current building, property, banking, dealership, jobs, tutorial, mission and LAN capabilities when regrouping existing routes.

Current gameplay already has property plots, dealership and business catalogs, a small legacy item catalog, quest information, and BuildMart orders. Distinguish occupied or developed plots from finished residential listings. Keep any offer without a real fulfillment capability out of checkout. The shared host wallet and local construction projection cannot issue independent remote-player purchases until they have server-owned account and ownership context.

## Content and evidence targets

| Category | Unique functional products |
|---|---:|
| Personal belongings | 50 |
| Furniture | 60 |
| Household items | 50 |
| Tools and hardware | 40 |
| Automotive components and accessories | 50 |
| Grocery and consumables | 50 |
| Commercial supplies | 50 |
| Industrial equipment | 25 |
| Electronics | 25 |
| Clothing and accessories | 40 |

Also cover each available vehicle, property, business, weapon and supported attachment. Count distinct usable products and actual asset photos. Use a controlled studio for items and vehicle angles, plus world captures for property interiors, entrances and business facilities. The existing CC0 library contains rotary and stylized retro phone models. Neither fits the modern handheld device target without new art.

Keep UI local and checkout authoritative through the current world and ledger owners. The phone presents the order and receipt from the same gameplay systems used outside the device. Use the private Windows session, automated assertions, and [Gameplay Video QA SOP](../engineering/GAMEPLAY_VIDEO_QA_SOP.md) for every rendered regression run.
