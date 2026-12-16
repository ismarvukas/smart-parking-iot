using SmartParking.API.Models;
using Microsoft.EntityFrameworkCore;
using SmartParking.API.Data;

var builder = WebApplication.CreateBuilder(args);

builder.Services.AddDbContext<ApplicationDbContext>(options =>
    options.UseSqlite(
        builder.Configuration.GetConnectionString("DefaultConnection")
    )
);

builder.Services.AddControllers();
builder.Services.AddEndpointsApiExplorer();
builder.Services.AddSwaggerGen();

builder.Services.AddCors(options =>
{
    options.AddPolicy("Frontend", policy =>
    {
        policy.WithOrigins(
            "http://127.0.0.1:5500",
            "http://localhost:5500"
        )
        .AllowAnyHeader()
        .AllowAnyMethod();
    });
});

var app = builder.Build();

using (var scope = app.Services.CreateScope())
{
    var context = scope.ServiceProvider
        .GetRequiredService<ApplicationDbContext>();

    context.Database.EnsureCreated();

    if (!context.ParkingPlaces.Any())
    {
        context.ParkingPlaces.AddRange(
            new ParkingPlace { Name = "Parking 1", IsOccupied = false },
            new ParkingPlace { Name = "Parking 2", IsOccupied = false },
            new ParkingPlace { Name = "Parking 3", IsOccupied = false },
            new ParkingPlace { Name = "Parking 4", IsOccupied = false }
        );

        context.SaveChanges();
    }
}

if (app.Environment.IsDevelopment())
{
    app.UseSwagger();

    app.UseSwaggerUI(options =>
    {
        options.SwaggerEndpoint(
            "/swagger/v1/swagger.json",
            "SmartParking API V1"
        );
    });
}

app.UseCors("Frontend");
// app.UseHttpsRedirection();
app.UseAuthorization();
app.MapControllers();

app.Run();