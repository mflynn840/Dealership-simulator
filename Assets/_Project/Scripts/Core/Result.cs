namespace PineRidge.Core
{
    public struct Result<T>
    {
        public readonly bool Success;
        public readonly T Value;
        public readonly string Message;
        public Result(bool success, T value, string message = "")
        {
            Success = success; Value = value; Message = message;
        }
        public static Result<T> Ok(T value, string message = "") => new Result<T>(true, value, message);
        public static Result<T> Fail(string message) => new Result<T>(false, default(T), message);
    }
}
