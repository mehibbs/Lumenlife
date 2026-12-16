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

    // A distinct exact value at every float position catches row boundary
    // mistakes even on inputs which are usually zero in a real decision.
    static byte[] MindRecord()
    {
        var stream = new MemoryStream();
        var writer = new BinaryWriter(stream);
        writer.Write(42);
        writer.Write(262141);
        writer.Write(37);
        writer.Write(17);
        for (int i = 0; i < 799; ++i) writer.Write((float)(i - 400));
        return stream.ToArray();
    }

    static void CheckMind(EngineClient client, string session)
    {
        Reply reply = client.Call("Mind", "", 42);
        MindSample m = reply.Mind;
        Require(reply.Session == session && reply.Focus == 42 && reply.Tick == 262144 && !reply.Extinct);
        Require(m.Id == 42 && m.Tick == 262141 && m.Ordinal == 37 && m.HandDecisions == 17);
        var rows = new[] { m.Inputs, m.Previous, m.Memory, m.Leak, m.Hidden, m.Motors, m.Critic,
            m.Palm, m.HandInputs, m.Prior, m.Preference, m.Command,
            new[] { m.Error, m.Change, m.Reward, m.Baseline, m.Grip, m.GripPreference, m.GripPrior } };
        int[] lengths = { 32, 10, 10, 10, 420, 168, 42, 66, 22, 4, 4, 4, 7 };
        int value = -400;
        for (int i = 0; i < rows.Length; ++i)
        {
            Require(rows[i].Length == lengths[i]);
            foreach (float item in rows[i]) Require(item == value++);
        }
        Require(client.Call("Mind", "", 43).Mind == null);

        // Capture the actual pipe response, including success status.
        using (var pipe = new NamedPipeClientStream(".", client.PipeName, PipeDirection.InOut))
        using (var packet = new MemoryStream())
        {
            pipe.Connect(3000);
            var writer = new BinaryWriter(pipe);
            writer.Write(EngineWire.Desktop);
            EngineWire.Put(writer, session);
            EngineWire.Put(writer, "Mind");
            EngineWire.Put(writer, "");
            writer.Write(42);
            writer.Flush();
            pipe.CopyTo(packet);
            Require(packet.Length == 3262);
            packet.Position = 4;
            bool rejected = false;
            try { EngineWire.ReadMind(new BinaryReader(packet), session, 43); }
            catch (InvalidDataException) { rejected = true; }
            Require(rejected);
            packet.SetLength(packet.Length - 1);
            packet.Position = 4;
            rejected = false;
            try { EngineWire.ReadMind(new BinaryReader(packet), session, 42); }
            catch (EndOfStreamException) { rejected = true; }
            Require(rejected);
        }
        Console.WriteLine("PASS all 799 float positions, 3262-byte Mind response, wrong ID and truncation");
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
                if (request.Verb == "Mind")
                {
                    result.Focus = request.Number;
                    if (request.Number == 42) result.MindRecord = MindRecord();
                }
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
        CheckMind(client, session);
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
