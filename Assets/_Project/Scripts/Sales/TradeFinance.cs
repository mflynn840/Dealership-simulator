using UnityEngine;
using PineRidge.Core;
using PineRidge.Vehicles;
using PineRidge.Customers;

namespace PineRidge.Sales
{
    /// <summary>
    /// M3 trade-in and finance helpers (plan sections 6-7):
    /// - TradeInService: appraise a customer's trade vehicle and fold its value
    ///   into the deal (low offers reduce fairness/referrals).
    /// - FinanceService: fictional lender bands with term, deposit, payment,
    ///   total cost, approval confidence and dealership payout.
    /// </summary>
    public static class TradeInService
    {
        // Appraise a trade-in vehicle: base market value scaled by condition and demand.
        public static int Appraise(VehicleInstance trade, float demandMultiplier = 1f)
        {
            if (trade == null || trade.definition == null) return 0;
            float conditionFactor = 0.5f + (trade.condition * 0.5f);
            int baseValue = trade.definition.baseMarketValue;
            return Mathf.RoundToInt(baseValue * conditionFactor * demandMultiplier);
        }

        // Player offer vs appraisal: fair offers keep goodwill; low offers hurt referrals.
        public static Result<int> MakeOffer(VehicleInstance trade, int offer, out float fairness)
        {
            fairness = 1f;
            int appraisal = Appraise(trade);
            if (offer <= 0) return Result<int>.Fail("Offer must be positive");
            fairness = appraisal > 0 ? (float)offer / appraisal : 1f;
            if (fairness < 0.6f)
                GameEvents.PublishNotify("Low trade-in offer — customer may remember this.");
            return Result<int>.Ok(offer, "Trade-in offer $" + offer.ToString("N0") + " (appraised $" + appraisal.ToString("N0") + ")");
        }
    }

    public static class FinanceService
    {
        public enum LenderBand { CashBuyer, Strong, Stable, Limited, Challenged }

        [ System.Serializable]
        public class FinanceQuote
        {
            public LenderBand band;
            public int termMonths;
            public int deposit;
            public int monthlyPayment;
            public int totalCost;
            public float approvalConfidence;
            public int dealershipPayout;
        }

        // Map a customer's trust/patience to a fictional lender band.
        public static LenderBand BandFor(CustomerInstance customer)
        {
            if (customer == null) return LenderBand.CashBuyer;
            float score = customer.trust * 0.6f + customer.patience * 0.4f;
            if (score >= 1.0f) return LenderBand.Strong;
            if (score >= 0.7f) return LenderBand.Stable;
            if (score >= 0.4f) return LenderBand.Limited;
            return LenderBand.Challenged;
        }

        // Generate a transparent finance quote for a price. Never hides total cost.
        public static FinanceQuote Quote(CustomerInstance customer, int price, int months = 60)
        {
            var band = BandFor(customer);
            int deposit = Mathf.RoundToInt(price * 0.1f);
            float apr = band switch
            {
                LenderBand.Strong => 0.04f,
                LenderBand.Stable => 0.07f,
                LenderBand.Limited => 0.11f,
                _ => 0.16f
            };
            float approval = band switch
            {
                LenderBand.Strong => 0.95f,
                LenderBand.Stable => 0.85f,
                LenderBand.Limited => 0.7f,
                _ => 0.5f
            };
            int financed = price - deposit;
            float monthlyRate = apr / 12f;
            int monthly = financed > 0 && months > 0
                ? Mathf.RoundToInt(financed * monthlyRate / (1f - Mathf.Pow(1f + monthlyRate, -months)))
                : Mathf.RoundToInt(financed / Mathf.Max(1, months));
            int totalCost = deposit + monthly * months;
            // Dealership payout: cash price plus a small finance commission.
            int payout = price + Mathf.RoundToInt(price * 0.02f);

            return new FinanceQuote
            {
                band = band,
                termMonths = months,
                deposit = deposit,
                monthlyPayment = monthly,
                totalCost = totalCost,
                approvalConfidence = approval,
                dealershipPayout = payout
            };
        }

        public static string Describe(FinanceQuote q)
        {
            return q.band + " | " + q.termMonths + " mo | deposit $" + q.deposit.ToString("N0") +
                   " | $" + q.monthlyPayment.ToString("N0") + "/mo | total $" + q.totalCost.ToString("N0") +
                   " | approval " + (q.approvalConfidence * 100f).ToString("F0") + "%";
        }
    }
}