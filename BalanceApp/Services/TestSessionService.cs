using System;
using System.Threading.Tasks;
using BalanceApp.Models;
using System.Collections.Generic;
using Microsoft.EntityFrameworkCore;
using System.Linq;

namespace BalanceApp.Services;

// A DbContext is not thread-safe and its change tracker keeps every entity it
// has seen, so each operation uses its own short-lived context.
public class TestSessionService
{
    public async Task<int> SaveSessionAsync(TestSession session)
    {
        try
        {
            using var context = new BalanceDbContext();

            var patient = await context.Patients.FindAsync(session.PatientId);
            if (patient == null) throw new Exception("Patient not found");

            session.Patient = patient;
            session.BMI = CalculateBmi(patient);

            context.TestSessions.Add(session);
            await context.SaveChangesAsync();
            return session.SessionId;
        }
        catch (Exception ex)
        {
            Console.WriteLine($"Error saving session: {ex.Message}");
            throw;
        }
    }

    // BMI = weight (kg) / height (m)^2; 0 when height or weight is missing.
    private static double CalculateBmi(Patient patient)
    {
        if (patient.Height is not > 0 || patient.Weight is not > 0) return 0;

        double heightM = patient.Height.Value / 100.0;
        return Math.Round(patient.Weight.Value / (heightM * heightM), 1);
    }

    // Session list only; samples are loaded per session with GetSamplesAsync.
    public async Task<List<TestSession>> GetSessionsByPatientIdAsync(int patientId)
    {
        using var context = new BalanceDbContext();
        return await context.TestSessions
            .AsNoTracking()
            .Where(s => s.PatientId == patientId)
            .OrderByDescending(s => s.TestDate)
            .ToListAsync();
    }

    public async Task<List<TestSample>> GetSamplesAsync(int sessionId)
    {
        using var context = new BalanceDbContext();
        return await context.TestSamples
            .AsNoTracking()
            .Where(s => s.SessionId == sessionId)
            .OrderBy(s => s.Index)
            .ToListAsync();
    }

    public async Task DeleteSessionAsync(int sessionId)
    {
        using var context = new BalanceDbContext();
        var session = await context.TestSessions.FindAsync(sessionId);
        if (session != null)
        {
            // TestSamples are removed by the ON DELETE CASCADE foreign key
            context.TestSessions.Remove(session);
            await context.SaveChangesAsync();
        }
    }
}
