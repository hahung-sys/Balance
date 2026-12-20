using System.Collections.Generic;
using System.Linq;
using System.Threading.Tasks;
using BalanceApp.Models;
using Microsoft.EntityFrameworkCore;

namespace BalanceApp.Services;

// One short-lived DbContext per operation (see TestSessionService).
public class PatientService
{
    public async Task<List<Patient>> GetAllPatientsAsync()
    {
        using var context = new BalanceDbContext();
        return await context.Patients.AsNoTracking().OrderByDescending(p => p.CreatedAt).ToListAsync();
    }

    public async Task<Patient> AddPatientAsync(Patient patient)
    {
        using var context = new BalanceDbContext();
        context.Patients.Add(patient);
        await context.SaveChangesAsync();
        return patient;
    }

    public async Task DeletePatientAsync(int id)
    {
        using var context = new BalanceDbContext();
        var patient = await context.Patients.FindAsync(id);
        if (patient != null)
        {
            context.Patients.Remove(patient);
            await context.SaveChangesAsync();
        }
    }

    // Add search/filter methods later if needed
}
