using PineRidge.Core;
using NUnit.Framework;

namespace PineRidge.Tests.EditMode
{
    public class ResultTests
    {
        [Test]
        public void Ok_HasSuccessTrueAndValue()
        {
            var r = Result<int>.Ok(42);
            Assert.That(r.Success, Is.True);
            Assert.That(r.Value, Is.EqualTo(42));
            Assert.That(r.Message, Is.EqualTo(""));
        }

        [Test]
        public void Ok_CarriesMessage()
        {
            var r = Result<bool>.Ok(true, "done");
            Assert.That(r.Success, Is.True);
            Assert.That(r.Message, Is.EqualTo("done"));
        }

        [Test]
        public void Fail_HasSuccessFalseDefaultValueAndMessage()
        {
            var r = Result<int>.Fail("nope");
            Assert.That(r.Success, Is.False);
            Assert.That(r.Value, Is.EqualTo(0));
            Assert.That(r.Message, Is.EqualTo("nope"));
        }

        [Test]
        public void Fail_ReferenceTypeHasNullValue()
        {
            var r = Result<string>.Fail("bad");
            Assert.That(r.Success, Is.False);
            Assert.That(r.Value, Is.Null);
        }
    }
}