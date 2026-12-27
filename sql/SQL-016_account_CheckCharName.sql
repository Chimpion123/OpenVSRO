-- Reconstructed best-match from OpenVSRO GlobalManager/GlobalManagerJobs.cpp:147-180.
-- NOTE: Exact original semantics of @byFlag1/@byFlag2/@byFlag3 are not documented in OpenVSRO.
-- Returns 1 byte (TINYINT): 0 = available, 1 = already exists in SR_ShardCharNames.
-- Compatible with SQL Server 2008+.
USE [SRO_VT_ACCOUNT]
GO

IF OBJECT_ID(N'[dbo].[_CheckCharName]', N'P') IS NOT NULL
    DROP PROCEDURE [dbo].[_CheckCharName];
GO

CREATE PROCEDURE [dbo].[_CheckCharName]
    @byFlag1    TINYINT,
    @szCharName VARCHAR(64),
    @byFlag2    TINYINT,
    @byFlag3    TINYINT
AS
BEGIN
    SET NOCOUNT ON;

    IF (@szCharName IS NULL OR LTRIM(RTRIM(@szCharName)) = '')
    BEGIN
        SELECT CONVERT(TINYINT, 1);
        RETURN;
    END

    IF EXISTS
    (
        SELECT 1
        FROM [dbo].[SR_ShardCharNames] WITH (NOLOCK)
        WHERE [CharName] = @szCharName
    )
    BEGIN
        SELECT CONVERT(TINYINT, 1);
        RETURN;
    END

    SELECT CONVERT(TINYINT, 0);
END
GO
