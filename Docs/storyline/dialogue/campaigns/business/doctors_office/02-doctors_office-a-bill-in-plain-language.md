---
noteId: "de49c260f9c711f1bf1cdb1a40483c15"
tags: []

---

# A Bill in Plain Language

- Quest ID: doctors_office-02-a-bill-in-plain-language
- Campaign: [Open Doors](README.md)
- Status: authored for full-game scope; runtime implementation pending where absent.
- Contact: Dr. Emi Sato
- Location: Cedar Clinic Billing Desk
- Prerequisite: previous chapter completed; chapter 1 begins this campaign.

## Story

A patient disputes a fee because a coverage record was not attached. The service is logged, but no duplicate charge should be attempted.

## Objective

Reconcile the visit, validate coverage, and issue one corrected statement or refund.

## Player decision

Pause billing until the payer responds or settle only the undisputed amount with consent.

## Consequence

A full pause protects against error but delays payment; partial settlement keeps the account moving.

## Completion and follow-up

Complete only after the server records the objective once and reconciles the related funds, inventory, service, ownership, or case state. The contact acknowledges the outcome; the next chapter begins from this saved state.

## Dialogue

### [doctors_office-02-a-bill-in-plain-language-01] doctor_sato | natural conversational delivery, distinct emotion, no added words

A bill should explain the visit and the amount. Let us read it together.

### [doctors_office-02-a-bill-in-plain-language-02] clerk | natural conversational delivery, distinct emotion, no added words

The coverage code is on the appointment but missing from the settlement record.

### [doctors_office-02-a-bill-in-plain-language-03] candidate | natural conversational delivery, distinct emotion, no added words

I agreed to the visit, not a second charge while the first is being checked.

### [doctors_office-02-a-bill-in-plain-language-04] doctor_sato | natural conversational delivery, distinct emotion, no added words

You are right. We stop the duplicate attempt and send a statement you can understand.
