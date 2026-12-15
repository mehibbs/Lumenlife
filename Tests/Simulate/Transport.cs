using System;
using System.IO;
using System.IO.Pipes;
using System.Text;
using System.Threading;

internal static class Transport
{
    static void Require(bool ok)
    {
        if (!ok) throw new InvalidDataException("Transport mismatch.");
    }

    static void Main()
    {
        string profile = Path.Combine(Path.GetTempPath(), Guid.NewGuid().ToString("N"));
        string session = Guid.NewGuid().ToString("N");
        bool quit = false;
        var server = new Thread(delegate()
        {
            EngineWire.Serve(profile, delegate(Request request)
            {
                if (request.Verb != "Status" && request.Session != session)
                    throw new IOException("Different world");
                if (request.Verb == "Quit") quit = true;
                var result = new Reply { Session = session, Speed = -1, Tick = 262144, Name = "Tide · 1" };
                if (request.Verb == "Frame")
                {
                    result.Values = new double[40];
                    result.Values[39] = request.Number;
                    result.Points = new double[448 * 6];
                    result.Series = new double[2048 * 24];
                    result.Series[2047 * 24] = 7;
                    result.Events = new int[96];
                    result.Terrain = new byte[181 * 118];
                }
                return result;
            }, delegate(int from) { return BitConverter.GetBytes(from); }, delegate { return quit; });
        });
        server.IsBackground = true;
        server.Start();

        var client = new EngineClient(profile);
        bool rejected = false;
        try { client.Call("Save"); }
        catch (IOException error) { rejected = error.Message == "Different world"; }
        Require(rejected);
        Require(client.Connect().Session == session);
        for (int sample = 0; sample < 50; ++sample)
        {
            Reply frame = client.Call("Frame", "", sample);
            Require(frame.Name == "Tide · 1" && frame.Tick == 262144 && frame.Speed == -1);
            Require(frame.Series[2047 * 24] == 7 && frame.Values[39] == sample);
        }

        using (var closed = new NamedPipeClientStream(".", client.PipeName, PipeDirection.InOut))
        {
            closed.Connect(3000);
            closed.WriteByte(0);
        }
        using (var pipe = new NamedPipeClientStream(".", client.PipeName, PipeDirection.InOut))
        {
            pipe.Connect(3000);
            var writer = new BinaryWriter(pipe);
            writer.Write(0x31454c4c);
            writer.Write(Encoding.ASCII.GetBytes(session));
            writer.Write(1);
            writer.Write(87);
            writer.Flush();
            var reader = new BinaryReader(pipe);
            Require(reader.ReadInt32() == 1 && reader.ReadInt32() == -1);
            Require(reader.ReadInt32() == 4 && reader.ReadInt32() == 87);
        }
        client.Call("Quit");
        Require(server.Join(5000));
        Console.WriteLine("PASS session rejection, desktop frames, client disconnect and 3D wire");
    }
}
