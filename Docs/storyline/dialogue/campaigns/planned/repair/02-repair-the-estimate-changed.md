---
noteId: "de4b7017f9c711f1bf1cdb1a40483c15"
tags: []

---

# The Estimate Changed

- Quest ID: repair-02-the-estimate-changed
- Campaign: [Keep the County Moving](README.md)
- Status: authored for full-game scope; runtime implementation pending where absent.
- Contact: Ruth Bell
- Location: Bell Street Repair
- Prerequisite: previous chapter completed; chapter 1 begins this campaign.

## Story

A customer finds an extra invoice line after approving one repair. Ruth checks the work log and removes any service lacking consent.

## Objective

Compare approvals with the final invoice, refund unauthorized charges, and issue a new estimate.

## Player decision

Stop work for approval or finish only the already authorized repair.

## Consequence

Stopping protects consent and delays return; limited completion handles only the agreed issue.

## Completion and follow-up

Complete only after the server records the objective once and reconciles the related funds, inventory, service, ownership, or case state. The contact acknowledges the outcome; the next chapter begins from this saved state.

## Dialogue

### [repair-02-the-estimate-changed-01] repair_owner | natural conversational delivery, distinct emotion, no added words

If the approval is not on the ticket, the charge does not belong on the invoice.

### [repair-02-the-estimate-changed-02] candidate | natural conversational delivery, distinct emotion, no added words

I agreed to the first estimate. Nobody asked me about this extra line.

### [repair-02-the-estimate-changed-03] clerk | natural conversational delivery, distinct emotion, no added words

The work log shows no approval. I can remove the line and schedule a proper quote.

### [repair-02-the-estimate-changed-04] repair_owner | natural conversational delivery, distinct emotion, no added words

That is the correction. We refund it and wait for consent before additional work.
