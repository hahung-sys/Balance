using BalanceApp.Models;
using Microsoft.EntityFrameworkCore;
using System;

namespace BalanceApp.Services
{
    public class BalanceDbContext : DbContext
    {
        public DbSet<User> Users { get; set; }
        public DbSet<Patient> Patients { get; set; }
        public DbSet<TestSession> TestSessions { get; set; }
        public DbSet<TestSample> TestSamples { get; set; }

        protected override void OnConfiguring(DbContextOptionsBuilder optionsBuilder)
        {
            // SQLite file in the working directory; the schema is created by
            // DataSeeder via EnsureCreated (the project has no EF migrations).
            optionsBuilder.UseSqlite("Data Source=BalanceApp.db");
        }

        protected override void OnModelCreating(ModelBuilder modelBuilder)
        {
            base.OnModelCreating(modelBuilder);

            // Configure TestSample to act as high-volume data
            modelBuilder.Entity<TestSample>()
                .HasIndex(s => s.SessionId); // Optimize query by Session
        }
    }
}
