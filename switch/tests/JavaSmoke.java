public final class JavaSmoke {
    public static void main(String[] args) {
        if (args.length != 2 || !args[0].equals("hello") ||
            !args[1].equals("\uD83D\uDE00")) {
            throw new AssertionError("Incorrect Java arguments");
        }
        System.out.println("Java smoke passed");
    }
}
