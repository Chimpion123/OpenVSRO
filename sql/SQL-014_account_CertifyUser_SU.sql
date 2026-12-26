-- Reconstructed best-match from OpenVSRO GatewayServer/CertifyDB.cpp:82-87,394-409.
-- NOTE: Original Yahoo Korea UDB "#$" internal rules are not in OpenVSRO or vSRO 1.188.
-- Returns CERTIFY_RESULT_ROW (5 bytes): {byResult TINYINT, dwJID INT}.
--   0 = ok, 1 = wrong/missing account or password, 2 = blocked (_BlockedUser Type = 1).
-- Compatible with SQL Server 2008+.
USE [SRO_VT_ACCOUNT]
GO

IF OBJECT_ID(N'[dbo].[_CertifyUser_SU]', N'P') IS NOT NULL
    DROP PROCEDURE [dbo].[_CertifyUser_SU];
GO

CREATE PROCEDURE [dbo].[_CertifyUser_SU]
    @szUserID   VARCHAR(25),
    @szPassword VARCHAR(50)
AS
BEGIN
    SET NOCOUNT ON;

    DECLARE @nUserJID INT;
    SET @nUserJID = 0;

    SELECT @nUserJID = [JID]
    FROM [dbo].[TB_User] WITH (NOLOCK)
    WHERE [StrUserID] = @szUserID AND [password] = @szPassword;

    IF (@nUserJID = 0 OR @nUserJID IS NULL OR @@ERROR <> 0 OR @@ROWCOUNT = 0)
    BEGIN
        SELECT CONVERT(TINYINT, 1), CONVERT(INT, 0);
        RETURN;
    END

    IF EXISTS
    (
        SELECT 1
        FROM [dbo].[_BlockedUser] WITH (NOLOCK)
        WHERE [UserJID] = @nUserJID
          AND [Type] = 1
          AND GETDATE() BETWEEN [timeBegin] AND [timeEnd]
    )
    BEGIN
        SELECT CONVERT(TINYINT, 2), @nUserJID;
        RETURN;
    END

    SELECT CONVERT(TINYINT, 0), @nUserJID;
END
GO
